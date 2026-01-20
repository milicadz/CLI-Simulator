#include "Analyzer.h"
#include "Command.h"
#include "Redirector.h"
#include "Pipe.h"
#include <iostream>
#include <sstream>
#include <ctime>
#include <cctype>
#include <vector>
#include <fstream>
#include <string>
#include <filesystem>

//Globalni flag koji oznacava da li se koristi cevovod
bool g_inPipelineContext = false;

using namespace std;

AnalyzerX::AnalyzerX(Reader* reader) {
    m_reader = reader;
}

string analyzeInputRedirection(const string& inputFile, bool onlyFirstLine = false) {
    if (inputFile.empty()) return "";

    try {
        ifstream file(inputFile);
        if (!file) throw runtime_error("Ne moze da se otvori fajl: " + inputFile);

        if (onlyFirstLine) {
            string firstLine;
            getline(file, firstLine);
            return firstLine;
        }
        string fileContent((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
        return fileContent;
    }
    catch (const exception& e) {
        cout << "Greska: " << e.what() << endl;
        return "";
    }
}

//Ova funkcija postoji zbog komandi gde imamo potrebu da procitamo samo prvu liniju iz fajla
static string readFirstLine(const string& inputFile) {
    try {
        ifstream file(inputFile);
        if (!file) throw runtime_error("Ne moze da se otvori fajl: " + inputFile);

        string firstLine;
        getline(file, firstLine);
        return firstLine;
    }
    catch (const exception& e) {
        cout << "Greska: " << e.what() << endl;
        return "";
    }
}

//Kod nekih komandi citamo samo prvu rec iz fajla jer je ta rec naziv fajla a fajl ne moze imati razmake u nazivu
static string readFirstWord(const string& inputFile) {
    ifstream file(inputFile);
    if (!file.is_open()) {
        cout << "Greska: Ne moze da se otvori fajl " << inputFile << endl;
        return "";
    }
    string word;
    file >> word;
    return word;
}

Command* AnalyzerX::parseIt(string& line) {
    if (line.length() > 512) {
        line = line.substr(0, 512);
    }

    if (!validateCommand(line)) {
        cout << "Greska " << endl;
        return nullptr;
    }

    string inputFile;
    string outputFile;
    bool outputAppend = false;
    {
        string rebuilt;//Ako prepoznamo redirekciju izbacujemo delove sa < i > i cuvamo ostatak u rebuilt
        size_t i = 0;
        while (i < line.size()) {
            char c = line[i];
            if (c == '<') {
                if (!inputFile.empty()) {
                    cout << "Greska: Dupla ulazna redirekcija" << endl;
                    return nullptr;
                }
                ++i;
                while (i < line.size() && isspace(static_cast<unsigned char>(line[i]))) ++i;
                if (i >= line.size()) {
                    cout << "Greska: Nedostaje ime fajla posle '<'" << endl;
                    return nullptr;
                }
                size_t start = i;
                while (i < line.size() && line[i] != '<' && line[i] != '>' && line[i] != '|') ++i;
                size_t end = i;
				//Petlja ispod brise sve beline sa kraja imena fajla iduci zdesna nalevo
                while (end > start && isspace(static_cast<unsigned char>(line[end - 1]))) --end;
                if (end == start) {
                    cout << "Greska: Nedostaje ime fajla posle '<'" << endl;
                    return nullptr;
                }
                inputFile = line.substr(start, end - start);
                continue;//Preskocice se dodavanje '<' u rebuilt
            }
            else if (c == '>') {
                if (!outputFile.empty()) {
                    cout << "Greska: Dupla izlazna redirekcija" << endl;
                    return nullptr;
                }
                bool append = false;
                if (i + 1 < line.size() && line[i + 1] == '>') {
                    append = true;
                    i += 2;
                }
                else {
                    ++i;
                }
                outputAppend = append;
                while (i < line.size() && isspace(static_cast<unsigned char>(line[i]))) ++i;
                if (i >= line.size()) {
                    cout << "Greska: Nedostaje ime fajla za izlaznu redirekciju" << endl;
                    return nullptr;
                }
                size_t start = i;
                while (i < line.size() && line[i] != '<' && line[i] != '>' && line[i] != '|') ++i;
                size_t end = i;
                while (end > start && isspace(static_cast<unsigned char>(line[end - 1]))) --end;
                if (end == start) {
                    cout << "Greska: Nedostaje ime fajla za izlaznu redirekciju" << endl;
                    return nullptr;
                }
                outputFile = line.substr(start, end - start);
				continue;//Preskocice se dodavanje '>' u rebuilt
            }
            else {
				rebuilt.push_back(c);//Vracanje '<' ili '>' u rebuilt ako to nije deo redirekcije
                ++i;
            }
        }

		//Trimovanje belina sa pocetka i kraja rebuilt
        auto trim = [](string& s) {
            size_t a = s.find_first_not_of(" \t");
            if (a == string::npos) {
                s.clear();
                return;
            }
            size_t b = s.find_last_not_of(" \t");
            s = s.substr(a, b - a + 1);
        };
        trim(rebuilt);
        line.swap(rebuilt);
    }

    if (line.find('|') != string::npos) {
        Pipe pipe;
        stringstream cmdsStream;
        int nCmds = pipe.splitPipeCommands(line, cmdsStream);
        if (nCmds <= 0) return nullptr;
        pipe.executeEveryCommand(nCmds, cmdsStream, inputFile, outputFile, outputAppend);
        return nullptr;
    }

    istringstream stream(line);
    string command;
    stream >> command;

    Command* base = nullptr;
    bool needInputRedirect = false;

    if (command == "echo") {
        string text;
        getline(stream, text);
        bool waitForEOF = text.empty();
        if (!inputFile.empty()) {
            if (waitForEOF) {
                text = inputFile;
                waitForEOF = false;
            }
            inputFile.clear();
        }
        base = new EchoCommand(text, waitForEOF);
    }
    else if (command == "time") {
        base = new TimeCommand();
    }
    else if (command == "date") {
        base = new DateCommand();
    }
    else if (command == "wc") {
        string text;
        bool countWords = false, countChars = false;
        bool waitForEOF = false;
        string option;
        while (stream >> option) {
            if (option == "-w") countWords = true;
            else if (option == "-c") countChars = true;
            else {
                if (!option.empty() && option.front() == '"') {
                    text = option.substr(1);
                    string rest;
                    getline(stream, rest);
                    text += rest;
                    size_t closing = text.find('"');
                    if (closing != string::npos) {
                        text = '"' + text.substr(0, closing) + '"';
                    }
                    else {
                        cout << "Greska- Ima otvoren navodnik ali ne i zatvoren" << endl;
                        return nullptr;
                    }
                }
                else {
                    text = option;
                }
                break;
            }
        }
        if (text.empty()) waitForEOF = true;
        if (!inputFile.empty()) {
            if (waitForEOF) {
                text = inputFile;
                waitForEOF = false;
                inputFile.clear();
            }
            else {
                text = analyzeInputRedirection(inputFile);
                if (text.empty()) return nullptr;
                inputFile.clear();
            }
        }
        base = new WCCommand(text, countWords, countChars, waitForEOF);
    }
    else if (command == "touch") {
        string filename;
        stream >> filename;
        if (!inputFile.empty()) {
            filename = readFirstWord(inputFile);
            if (filename.empty()) return nullptr;
            inputFile.clear();
        }
        if (filename.empty()) {
            cout << "Greska- Nije uneto ime fajla " << endl;
            return nullptr;
        }
        base = new TouchCommand(filename);
    }
    else if (command == "prompt") {
        string rest;
        getline(stream, rest);
        size_t a = rest.find_first_not_of(" \t");
        if (a == string::npos) rest.clear();
        else {
            size_t b = rest.find_last_not_of(" \t");
            rest = rest.substr(a, b - a + 1);
        }
        string fileName;
        string name;
        bool fileNameExists = false;
        if (rest.empty()) {
            if (!inputFile.empty()) {
                fileNameExists = true;
                fileName = inputFile;
                inputFile.clear();
            }
            else {
                cout << "Greska- Nije uneto nista " << endl;
                return nullptr;
            }
        }
        else {
            if (rest.front() == '"' && rest.back() == '"' && rest.size() >= 2) {
                name = rest.substr(1, rest.size() - 2);
                fileNameExists = false;
            }
            else {
                fileNameExists = true;
                fileName = rest;
            }
            if (!inputFile.empty()) {
                inputFile.clear();
            }
        }
        base = new PromptCommand(fileNameExists, fileName, name);
    }
    else if (command == "truncate") {
        string filename;
        stream >> filename;
        if (!inputFile.empty()) {
            filename = readFirstWord(inputFile);
            if (filename.empty()) return nullptr;
            inputFile.clear();
        }
        if (filename.empty()) {
            cout << "Greska- Nije uneto ime fajla " << endl;
            return nullptr;
        }
        base = new TruncateCommand(filename);
    }
    else if (command == "rm") {
        string filename;
        stream >> filename;
        if (!inputFile.empty()) {
            filename = readFirstWord(inputFile);
            if (filename.empty()) return nullptr;
            inputFile.clear();
        }
        if (filename.empty()) {
            cout << "Greska- Nije uneto ime fajla " << endl;
            return nullptr;
        }
        base = new RMCommand(filename);
    }
    else if (command == "tr") {
        string rest;
        getline(stream, rest);
        auto trim = [](string& s) {
            size_t a = s.find_first_not_of(" \t");
            if (a == string::npos) {
                s.clear();
                return;
            }
            size_t b = s.find_last_not_of(" \t");
            s = s.substr(a, b - a + 1);
        };
        trim(rest);

        if (!inputFile.empty()) {
            if (rest.empty()) rest = inputFile;
            else rest = inputFile + " " + rest;
            inputFile.clear();
        }

        if (rest.empty()) {
            cout << "Greska- tr: nedostaju argumenti" << endl;
            return nullptr;
        }

        if (rest.front() == '"') {
            size_t closing = rest.find('"', 1);
            if (closing == string::npos) {
                cout << "Greska- tr: nema zatvoreni navodnik" << endl;
                return nullptr;
            }
            string first = rest.substr(1, closing - 1);//Unutrasnji tekst
            string after = rest.substr(closing + 1);//Tekst posle zatvorenog navodnika
            trim(after);

            if (after.empty()) {
                //Slucaj kada imamo samo jedan argument, koji je unutar navodnika
                bool wait = !g_inPipelineContext;
                if (g_inPipelineContext) {
					return new TRCommand(first, "", "", 1, false);//U cevovodu ne cekamo na EOF
                }
                return new TRCommand(first, "", "", 1, wait);
                //Kreiramo TRCommand sa jednim argumentom
            }

            else {
                //Parsiramo tekst posle zatvorenih " u tokene
                istringstream ss(after);
                vector<string> tokens;
                string tmp;
                while (ss >> tmp) {
                    tokens.push_back(tmp);
                }

                //Slucaj da je tr u cevovodu
                if (g_inPipelineContext && tokens.size() == 1) {
                    return new TRCommand(first, tokens[0], "", 2, false); // argCount=2 => source iz stream-a
                }

                if (tokens.size() != 2) {
                    cout << "Greska- tr: posle quoted izvora moraju biti tacno 2 argumenta" << endl;
                    return nullptr;
                }
                return new TRCommand("\"" + first + "\"", tokens[0], tokens[1], 3, false);
            }
        }
        else {
            istringstream ss(rest);
            vector<string> toks;
            string t;
            while (ss >> t) toks.push_back(t);

            if (toks.size() == 3) {
                if (!toks[0].empty() && toks[0][0] == '<') toks[0].erase(0, 1);
                return new TRCommand(toks[0], toks[1], toks[2], 3, false);
            }
            if (toks.size() == 2 && g_inPipelineContext) {//Cevovod i dva argumenta-prvi je iz streama
                return new TRCommand("", toks[0], toks[1], 2, false);
            }
            cout << "Greska- tr: nevalidan broj argumenata" << endl;
            return nullptr;
        }
    }

    else if (command == "head") {
        auto trim = [](string& s) {
            size_t a = s.find_first_not_of(" \t");
            if (a == string::npos) { s.clear(); return; }
            size_t b = s.find_last_not_of(" \t");
            s = s.substr(a, b - a + 1);
        };

        string firstTok;
        if (!(stream >> firstTok)) {
            cout << "Greska- head: nedostaje -nBROJ" << endl;
            return nullptr;
        }
        if (firstTok.size() < 3 || firstTok[0] != '-' || firstTok[1] != 'n') {
            cout << "Greska- head: prvi argument mora biti -nBROJ" << endl;
            return nullptr;
        }
        string numStr = firstTok.substr(2);
        if (numStr.empty() || numStr.size() > 5) {
            cout << "Greska- head: broj nije validan" << endl;
            return nullptr;
        }
        for (char c : numStr) if (!isdigit((unsigned char)c)) {
            cout << "Greska- head: broj nije validan" << endl;
            return nullptr;
        }
        int n = stoi(numStr);
        if (n <= 0 || n > 99999) {
            cout << "Greska- head: broj van opsega" << endl;
            return nullptr;
        }

        string rest;
        {
            string tmp;
            getline(stream, tmp);
            rest = tmp;
            trim(rest);
        }

        if (!inputFile.empty()) {
            if (rest.empty()) {
                rest = inputFile;
            } 
            inputFile.clear();
        }

        if (rest.empty()) {
            bool wait = !g_inPipelineContext;
            if (g_inPipelineContext) wait = false;
            return new HeadCommand(n, "", 1, wait);
        }
        else {
            if (rest.front() == '"') {
                size_t cpos = rest.find('"', 1);
                if (cpos == string::npos) {
                    cout << "Greska- head: nema zatvarajuci navodnik" << endl;
                    return nullptr;
                }
                string after = rest.substr(cpos + 1);
                trim(after);
                if (!after.empty()) {
                    cout << "Greska- head: previse argumenata" << endl;
                    return nullptr; 
                }
                string literal = rest.substr(1, cpos - 1);
                return new HeadCommand(n, "\"" + literal + "\"", 2, false);
            }
            else {
                size_t sp = rest.find_first_of(" \t");
                if (sp != string::npos) {
                    cout << "Greska- head: previse argumenata" << endl;
                    return nullptr;
                }
                return new HeadCommand(n, rest, 2, false);
            }
        }
    }
    else if (command == "batch") {
        string rest;
        getline(stream, rest);
        auto trim = [](string& s) {
            size_t a = s.find_first_not_of(" \t");
            if (a == string::npos) {
                s.clear();
                return;
            }
            size_t b = s.find_last_not_of(" \t");
            s = s.substr(a, b - a + 1);
        };
        trim(rest);

        bool waitForEOF = false;
        bool fromFile = false;
        string payload;

        if (!inputFile.empty()) {
            if (rest.empty()) {
                fromFile = true;
                payload = inputFile;
                inputFile.clear();
            }
            else {
                inputFile.clear();
            }
        }

        if (!fromFile) {
            if (rest.empty()) {
                waitForEOF = true;
            }
            else {
                if (rest.front() == '"' && rest.back() == '"' && rest.size() >= 2) {
                    payload = rest.substr(1, rest.size() - 2);
                }
                else {
                    if (rest.find_first_of(" \t") == string::npos) {
                        ifstream probe("./" + rest);
                        if (probe.is_open()) {
                            fromFile = true;
                            payload = rest;
                        }
                        else {
                            payload = rest;
                        }
                    }
                    else {
                        payload = rest;
                    }
                }
            }
        }

        base = new BatchCommand(waitForEOF, fromFile, payload);
    }
    else {
        return nullptr;
    }

    if (base && !inputFile.empty()) {
        base = new InputRedirector(base, inputFile);
    }
    if (base && !outputFile.empty()) {
        base = new OutputRedirector(base, outputFile, outputAppend);
    }

    return base;
}

bool AnalyzerX::validateCommand(const string& commandLine) {
    bool insideQuotes = false;
    for (size_t i = 0; i < commandLine.length(); i++) {
        char c = commandLine[i];
        if (c == '"') {
            insideQuotes = !insideQuotes;
            continue;
        }
        if (!insideQuotes) {
            if (!isalnum(c) && c != '-' && c != '_' && c != '.' && c != ' ' && c != '|' && c != '<' && c != '>' && c != '/') {
                m_reader->writeWarnings(commandLine, i);
                return false;
            }
        }
    }
    if (insideQuotes) {
        return false;
    }
    return true;
}
