#include "Pipe.h"
#include "Analyzer.h"
#include "Command.h"
#include "Executer.h"
#include "Reader.h"
#include <iostream>
#include <fstream>

extern bool g_inPipelineContext;

using namespace std;

Pipe::Pipe() : max_pipe_cmds(90) {}

Pipe::~Pipe() {}

int Pipe::splitPipeCommands(const string& line, stringstream& cmdsStream) {
    int nCmds = 0;
    size_t start = 0, end;
    while (nCmds < max_pipe_cmds) {
        end = line.find('|', start);//Prva pojava '|' posle pozicije start
        string segment;
        if (end == string::npos){
            segment = line.substr(start);
        }
        else{
            segment = line.substr(start, end - start);
        }
        // Trimujemo beline sa pocetka i kraja
        size_t first = segment.find_first_not_of(" \t");
        size_t last = segment.find_last_not_of(" \t");
        if (first != string::npos && last != string::npos) {
            segment = segment.substr(first, last - first + 1);
        }
        else {
            segment = "";//Ako je doslo do neke greske nemamo segment u ovom krugu
        }

        if (!segment.empty()) {
            cmdsStream << segment << '\n';
        }
        nCmds++;

        if (end == string::npos) {
            break;//Ako smo dosli do kraja linije i nema vise komandi izlazimo iz petlje
        }
        start = end + 1;
    }
    return nCmds;
}

static string extractCmdName(const string& seg) {
    istringstream iss(seg);
    string name;
    iss >> name;
    return name;
}

bool Pipe::validateSegments(int nCmds, const string* segments) {
    if (nCmds <= 0) return true;

    for (int i = 0; i < nCmds; ++i) {
        const string& seg = segments[i];

        // Pravila pozicioniranja specijalnih komandi
        if (nCmds > 1) {
            string cmdName = extractCmdName(seg);
            if (cmdName == "time" || cmdName == "date") {
                if (i != 0) {
                    cout << "Greska: Komanda '" << cmdName << "' mora biti na pocetku cevovoda" << endl;
                    return false;
                }
            }
            if (cmdName == "prompt" || cmdName == "touch" || cmdName == "truncate" || cmdName == "rm") {
                if (i != nCmds - 1) {
                    cout << "Greska: Komanda '" << cmdName << "' mora biti na kraju cevovoda" << endl;
                    return false;
                }
            }
        }

        bool hasIn = (seg.find('<') != string::npos);
        bool hasOutDouble = (seg.find(">>") != string::npos);
        bool hasOutSingle = false;
        size_t posTest = seg.find('>');
        if (posTest != string::npos) {
            if (!(posTest + 1 < seg.size() && seg[posTest + 1] == '>'))
                hasOutSingle = true;
        }
        bool hasOut = hasOutSingle || hasOutDouble;

        if (i == 0) {
            if (hasIn) {
                cout << "Greska: Dupla ili nevalidna ulazna redirekcija u prvoj komandi cevovoda" << endl;
                return false;
            }
            if (hasOut) {
                cout << "Greska: Izlazna redirekcija sme samo na kraju cele linije, ne u prvoj komandi cevovoda" << endl;
                return false;
            }
        }
        else if (i == nCmds - 1) {
            if (hasOut) {
                cout << "Greska: Dupla izlazna redirekcija u poslednjoj komandi (vec definisana globalno)" << endl;
                return false;
            }
            if (hasIn) {
                cout << "Greska: Ulazna redirekcija je dozvoljena samo u prvoj komandi cevovoda" << endl;
                return false;
            }
        }
        else {
            if (hasIn || hasOut) {
                cout << "Greska: Redirekcije nisu dozvoljene u srednjim komandama cevovoda" << endl;
                return false;
            }
        }
    }
    return true;
}

bool Pipe::executeEveryCommand(int nCmds,
    stringstream& cmdsStream,
    const string& inputFile,
    const string& finalOutputFile,
    bool appendFinal) {
    if (nCmds <= 0) return true;

    if (!finalOutputFile.empty() && appendFinal) {
        ifstream test(finalOutputFile);
        if (!test.is_open()) {
            cout << "Greska: Fajl '" << finalOutputFile << "' ne postoji za append (>>)" << endl;
            return false;
        }
    }

    if (nCmds > max_pipe_cmds) {
        cout << "Greska: Previse komandi u cevovodu " << endl;
        return false;
    }

    cmdsStream.clear();
    cmdsStream.seekg(0);

    string* segments = new string[nCmds];
    for (int i = 0; i < nCmds; ++i) {
        if (!getline(cmdsStream, segments[i])) {
            delete[] segments;
            cout << "Greska: Neocekivan kraj podataka za cevovod " << endl;
            return false;
        }
    }

    //Validacija (redirekcije + pozicije specijalnih komandi)
    if (!validateSegments(nCmds, segments)) {
        delete[] segments;
        return false;
    }

    istream* currentIn = &cin;
    ifstream fin;
    if (!inputFile.empty()) {
        fin.open(inputFile);
        if (!fin.is_open()) {
            cout << "Greska: Ne moze da se otvori ulazni fajl za cevovod " << inputFile << endl;
            delete[] segments;
            return false;
        }
        currentIn = &fin;
    }

    istringstream* prevResult = nullptr;
    ostringstream* tempOut = nullptr;
    string prevOutput;

    ExecuterForPipe executer;

    for (int i = 0; i < nCmds; ++i) {
        if (i > 0) {
            if (prevResult) { delete prevResult; prevResult = nullptr; }
            prevResult = new istringstream(prevOutput);
            currentIn = prevResult;
        }
        bool last = (i == nCmds - 1);

        string cmdLine = segments[i];
        AnalyzerX analyzer(nullptr);
        g_inPipelineContext = true;
        Command* cmd = analyzer.parseIt(cmdLine);
        g_inPipelineContext = false;
        if (!cmd) {
            cout << "Greska: Nevalidna komanda u cevovodu " << segments[i] << endl;
            if (prevResult) delete prevResult;
            delete[] segments;
            return false;
        }

        if (!last) {
            tempOut = new ostringstream();
            executer.executeCommand(cmd, *currentIn, *tempOut);
            prevOutput = tempOut->str();
            delete tempOut;
            tempOut = nullptr;
        }
        else {
            if (finalOutputFile.empty()) {
                executer.executeCommand(cmd, *currentIn, cout);
            }
            else {
                ios_base::openmode mode = ios::out | (appendFinal ? ios::app : ios::trunc);
                ofstream fout(finalOutputFile, mode);
                if (!fout.is_open()) {
                    cout << "Greska: Ne moze da se otvori fajl za izlaznu redirekciju " << finalOutputFile << endl;
                    if (prevResult) delete prevResult;
                    delete[] segments;
                    return false;
                }
                executer.executeCommand(cmd, *currentIn, fout);
            }
        }
    }

    if (prevResult) delete prevResult;
    delete[] segments;
    return true;
}
