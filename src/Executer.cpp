#include "Analyzer.h"
#include "Command.h"
#include "Executer.h"
#include "Reader.h"
#include <iostream>
#include <sstream>
#include <ctime>
#include <cctype>
#include <fstream>
#include <string>
#include <vector>
#include <filesystem>
#include <cstdio>

using namespace std;

void EchoCommand::execute(istream& in, ostream& out) {
    if (m_waitForEOF) handleMultiLineInput(in, out);
    else handleOneLineInput(m_text, out);
}

void TimeCommand::execute(istream& in, ostream& out) {
    time_t now = time(0);//Trenutno vreme
    tm ltm;//Lokalno vreme
    errno_t err = localtime_s(&ltm, &now);

    if (err != 0) {
        out << "Greska: localtime_s ne radi " << endl;
        return;
    }

    //Ispisivanje sati
    if (ltm.tm_hour < 10) {
        out << "0";
    }
    out << ltm.tm_hour << ":";

    //Ispisivanje minuta
    if (ltm.tm_min < 10) {
        out << "0";
    }
    out << ltm.tm_min << ":";

    //Ispisivanje sekundi
    if (ltm.tm_sec < 10) {
        out << "0";
    }
    out << ltm.tm_sec << endl;
}

void DateCommand::execute(istream& in, ostream& out) {
    time_t now = time(0);//Trenutno vreme
    tm ltm;//Lokalno vreme
    errno_t err = localtime_s(&ltm, &now);

    if (err != 0) {
        out << "Greska: localtime_s ne radi " << endl;
        return;
    }

    //Dan
    if (ltm.tm_mday < 10) {
        out << "0";
    }
    out << ltm.tm_mday << ".";

    //Mesec
    if (1 + ltm.tm_mon < 10) {
        out << "0";
    }
    out << 1 + ltm.tm_mon << ".";

    //Godina
    out << 1900 + ltm.tm_year << "." << endl;

}

void WCCommand::execute(istream& in, ostream& out) {
    if (m_waitForEOF) handleMultiLineInput(in, out);
    else handleOneLineInput(out);
}

void TouchCommand::execute(istream& in, ostream& out) {
    //Dodajemo radni direktorijum ispred naziva fajla
    string filePath = "./" + m_filename; // "./" oznacava trenutni direktorijum

    ifstream infile(filePath);
    if (infile.good()) {
        out << "Fajl vec postoji " << endl;
    }
    else {
        ofstream outfile(filePath);
        if (!outfile) {
            out << "Kreiranje fajla bezuspesno " << endl;
        }
    }
}

void PromptCommand::execute(istream& in, ostream& out) {
    if (m_fileExists) {
        try {
            ifstream f;
            f.exceptions(ios::failbit | ios::badbit);
            f.open(m_fileName);

            ostringstream buf;
            string line;
            bool first = true;
            while (getline(f, line)) {
                if (!first) buf << '\n';
                buf << line;
                first = false;
            }
            string content = buf.str();
            while (!content.empty() && (content.back() == '\r' || content.back() == ' ')) {
                content.pop_back();
            }
            if (content.empty()) content = "$ ";
            g_prompt = content + " ";
        }
        catch (const ios_base::failure&) {
            out << "Greska: Ne moze se otvoriti fajl: " << m_fileName << endl;
            return;
        }
    }
    else {
        string txt = m_name;
        size_t pos = 0;
        while ((pos = txt.find("\\n", pos)) != string::npos) {
            txt.replace(pos, 2, "\n");
            ++pos;
        }
        if (txt.empty()) txt = "$ ";
        g_prompt = txt + " ";
    }
}

void TruncateCommand::execute(istream& in, ostream& out) {
    if (m_filename.empty()) {
        out << "Greska: nije naveden fajl." << endl;
        return;
    }

    string filePath = "./" + m_filename;
    try {
        ofstream ofs;
        ofs.exceptions(ios::failbit | ios::badbit);
        ofs.open(filePath, ios::out | ios::trunc);
    }
    catch (const ios_base::failure&) {
        out << "Greska: ne moze se otvoriti fajl: " << m_filename << endl;
        return;
    }
}

void RMCommand::execute(istream& in, ostream& out) {
    if (m_filename.empty()) {
        out << "Greska: nije naveden fajl." << endl;
        return;
    }

    string filePath = "./" + m_filename;

    {
        ifstream probe(filePath);
        if (!probe.good()) {
            out << "Greska: fajl ne postoji: " << m_filename << endl;
            return;
        }
    }
    
    if (remove(filePath.c_str()) != 0) {
        out << "Greska: ne mogu da obrisem fajl: " << m_filename << endl;
    }
    //Else je uspeh – ne moramo nista da ispisujemo
}

void TRCommand::execute(istream& in, ostream& out) {
    if (m_waitForEOF) {
        handleMultiLineInput(in, out);
    }
    else {
        handleOneLineInput(in, out);
    }
}

void HeadCommand::execute(istream& in, ostream& out) {
    if (m_n <= 0 || m_n > 99999) {
        out << "Greska- head: nevalidan broj" << endl;
        return;
    }
    if (m_waitForEOF) handleMultiLineInput(in, out);
    else handleOneLineInput(in, out);
}

void BatchCommand::execute(istream& in, ostream& out) {
    vector<string> lines;

    //Lambda funkcija koja sve iz streama upisuje u lines
    auto loadLinesFromStream = [&](istream& src) {
        string l;
        while (getline(src, l)) {
            lines.push_back(l);
        }
    };

    if (m_waitForEOF) {
        //Multiline unos, ako je ulazni strim razlicit od cin, citamo iz in, a inace iz cin
        if (&in != &cin) loadLinesFromStream(in);
        else loadLinesFromStream(cin);
    }

    else if (m_fromFile) {
        ifstream f("./" + m_payload);
        if (!f.is_open()) {
            out << "Greska: batch ne moze da otvori fajl: " << m_payload << endl;
            return;
        }
        loadLinesFromStream(f);
    }

    else {
		//Jednolinijski unos, m_payload je jedna linija komandi
        if (!m_payload.empty()) {
            lines.push_back(m_payload);
        }
        //Ako je batch u cevovodu bez argumenta tretiramo ulazni tok kao listu komandi
        if (lines.empty() && &in != &cin) {
            loadLinesFromStream(in);
        }
    }

    if (lines.empty()) {
        return; //Nema sta da se izvrsi
    }

    //Lokalni Reader za prijavu gresaka (ne koristi se za realno citanje)
    class DummyReader : public Reader {
    public:
        DummyReader() {}
        string getNextLine(){ 
            return "";
        }
        bool endOfRead(){
            return true;
        }
        void writeWarnings(const string& cl, size_t pos) {
            //Batch sam ispisuje greske ispod
        }
    } dummyReader;

    AnalyzerX analyzer(&dummyReader);

    for (string& raw : lines) {
        //Trim
        size_t a = raw.find_first_not_of(" \t\r\n");
        if (a == string::npos) continue;
        size_t b = raw.find_last_not_of(" \t\r\n");
        string line = raw.substr(a, b - a + 1);
        if (line.empty()) continue;

        string copy = line; //Jer parseIt menja referencu
        Command* cmd = analyzer.parseIt(copy);
        if (!cmd) {
            out << "Greska: nevalidna komanda: " << line << endl;
            continue;
        }
        istringstream emptyIn("");
        cmd->execute(emptyIn, out);
        bool isAppend = false;
        string target;
    }
}
