#include "Analyzer.h"
#include "Command.h"
#include "Executer.h"
#include "Reader.h"
#include <iostream>
#include <sstream>
#include <ctime>
#include <cctype>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

using namespace std;

string g_prompt = "$ "; //Definicija globalnog prompta

EchoCommand::EchoCommand(string text, bool waitForEOF)
    : m_text(text), m_waitForEOF(waitForEOF) {
}

void EchoCommand::handleMultiLineInput(istream& in, ostream& out) {
    string line;
    stringstream collected;
    while (std::getline(in, line)) {
        collected << line << '\n';
    }
    m_text = collected.str();
    out << m_text;
    if (!m_text.empty() && m_text.back() != '\n') out << '\n';
}

void EchoCommand::handleOneLineInput(string text, ostream& out) {
    while (!text.empty() && isspace(text.front())) {
        text.erase(0, 1); // Ukloni vodece razmake
    }
    while (!text.empty() && isspace(text.back())) {
        text.pop_back(); // Ukloni zavrsne razmake
    }
    // Ako pocinje sa navodnicima, tretiramo kao tekst
    if (!text.empty() && text.front() == '"') {
        text.erase(0, 1);      // Ukloni otvoreni navodnik
        if (!text.empty() && text.back() == '"') {
            text.pop_back();   // Ukloni zatvoreni navodnik
        }

        size_t pos = 0;
        while ((pos = text.find("\\n", pos)) != string::npos) {
            text.replace(pos, 2, "\n");
            ++pos;
        }

        // Ispis teksta sa pravilno interpretiranim prelazima u nove redove
        istringstream stream(text);
        string line;
        while (getline(stream, line, '\n')) {
            out << line << endl;
        }

    }
    else {
        try {
            ifstream file(text);
            if (!file && text.rfind("./", 0) != 0) {
                file.open("./" + text);
            }
            if (!file) throw runtime_error("Nije se otvorio fajl: " + text);

            string line;
            while (getline(file, line)) {
                out << line << endl;
            }
        }
        catch (const exception& e) {
            out << e.what() << endl;
        }
    }
}

WCCommand::WCCommand(string text, bool countWords, bool countChars, bool waitForEOF)
    : m_text(text), m_countWords(countWords), m_countChars(countChars), m_waitForEOF(waitForEOF) {
}

void WCCommand::handleMultiLineInput(istream& in, ostream& out) {
    string line;
    stringstream collected;
    while (std::getline(in, line)) collected << line << '\n';
    m_text = collected.str();
    if (m_countWords) {
        istringstream ws(m_text);
        string w; int wc = 0; while (ws >> w) ++wc;
        out << wc << endl;
    }
    if (m_countChars) {
        int cc = 0;
        for (char c : m_text) ++cc;
        out << cc << endl;
    }
}

void WCCommand::handleOneLineInput(ostream& out) {
    while (!m_text.empty() && isspace(m_text.front())) {
        m_text.erase(0, 1);
    }
    while (!m_text.empty() && isspace(m_text.back())) {
        m_text.pop_back();
    }
    if (!m_text.empty() && m_text.front() == '"') {
        m_text.erase(0, 1);
        if (!m_text.empty() && m_text.back() == '"') {
            m_text.pop_back();
        }

        size_t pos = 0;
        while ((pos = m_text.find("\\n", pos)) != string::npos) {
            m_text.replace(pos, 2, "\n");
            ++pos;
        }

        // Brojanje reci i karaktera sa pravilno interpretiranim prelazima u nove redove
        if (m_countWords) {
            istringstream stream(m_text);
            string word;
            int word_count = 0;
            while (stream >> word) {
                ++word_count;
            }
            out << word_count << endl;
        }

        if (m_countChars) {
            int char_count = 0;
            for (char c : m_text) {
                ++char_count;
            }
            out << char_count << endl;
        }
    }
    else {
        try {
            ifstream file(m_text);
            if (!file) throw runtime_error("Nije se otvorio fajl: " + m_text);

            int total_word_count = 0;
            int total_char_count = 0;
            string line;

            while (getline(file, line)) {
                if (m_countWords) {
                    istringstream stream(line);
                    string word;
                    while (stream >> word) ++total_word_count;
                }
                if (m_countChars) {
                    total_char_count += line.size();
                }
            }

            if (m_countWords) out << total_word_count << endl;
            if (m_countChars) out << total_char_count << endl;
        }
        catch (const exception& e) {
            out << e.what() << endl;
        }
    }
}

TouchCommand::TouchCommand(string filename)
    : m_filename(filename) {
}

PromptCommand::PromptCommand(bool fileNameExists, string fileName, string name)
    : m_fileExists(fileNameExists), m_fileName(fileName), m_name(name) {
}

TruncateCommand::TruncateCommand(string filename)
    : m_filename(filename) {
}

RMCommand::RMCommand(string filename)
    : m_filename(filename) {
}

TRCommand::TRCommand(const string& a1, const string& a2, const string& a3, int count, bool wait)
    : m_arg1(a1), m_arg2(a2), m_arg3(a3), m_argCount(count), m_waitForEOF(wait) {
}

void TRCommand::handleMultiLineInput(istream& in, ostream& out) {
    string pattern = m_arg1;
    string line;
    stringstream collected;
    while (getline(in, line)) {
        size_t pos;
        while (!pattern.empty() && (pos = line.find(pattern)) != string::npos)
            line.erase(pos, pattern.size());
        collected << line << '\n';
    }
    out << collected.str();
}

void TRCommand::handleOneLineInput(istream& in, ostream& out) {
    //Source je stream (in)
    string source = m_arg1;
    string what, with;
    if (m_argCount == 2) {
        what = m_arg1;
        with = m_arg2;
        source.clear();
    }
    else {
        what = m_arg2;
        with = m_arg3;
    }

    //Uklanjamo navodnike sa pocetka i kraja what i with
    auto stripQuotes = [](string& s) {
        if (s.size() >= 2 && s.front() == '"' && s.back() == '"')
            s = s.substr(1, s.size() - 2);
        };
    stripQuotes(what);
    stripQuotes(with);

    string text;
    //Za slucaj da je source prazan, tj nema datog fajla ili stringa, citamo ceo ulazni tok in
    if (source.empty()) {
        ostringstream buf;
        buf << in.rdbuf();
        text = buf.str();
    }
    //String slucaj
    else if (source.size() >= 2 && source.front() == '"' && source.back() == '"') {
        text = source.substr(1, source.size() - 2);
    }
    //Fajl slucaj
    else {
        if (!source.empty() && source.front() == '<') source.erase(0, 1);
        ifstream f("./" + source);
        if (f.is_open()) {
            ostringstream buf;
            buf << f.rdbuf();
            text = buf.str();
        }
        else {
            text = source;
        }
    }

    if (what.empty()) {
        out << text;
        if (text.empty() || text.back() != '\n') out << '\n';
        return;
    }

    size_t pos = 0;
    while ((pos = text.find(what, pos)) != string::npos) {
        text.replace(pos, what.size(), with);
        pos += with.size();
    }
    out << text;
    if (text.empty() || text.back() != '\n') out << '\n';
}

HeadCommand::HeadCommand(int n, const string& source, int argCount, bool waitForEOF)
    : m_n(n), m_source(source), m_argCount(argCount), m_waitForEOF(waitForEOF) {
}

void HeadCommand::handleMultiLineInput(istream& in, ostream& out) {
    vector<string> keep;
    keep.reserve(m_n);
    string line;
    while (getline(in, line)) {
        if ((int)keep.size() < m_n) keep.push_back(line);
    }
    for (auto& l : keep) out << l << '\n';
}

void HeadCommand::handleOneLineInput(istream& in, ostream& out) {
    //Ovo je za pipe slucaj, imamo navodnike a argCount je 1
    if (m_argCount == 1 && m_source.empty()) {
        string line; int printed = 0;
        while (printed < m_n && getline(in, line)) {
            out << line << '\n';
            ++printed;
        }
        return;
    }
    string src = m_source;
    string text;
    if (src.size() >= 2 && src.front() == '"' && src.back() == '"') {
        text = src.substr(1, src.size() - 2);
    }
    else {
        if (!src.empty() && src.front() == '<') src.erase(0, 1);
        ifstream f("./" + src);
        if (f.is_open()) {
            string line; int printed = 0;
            while (printed < m_n && getline(f, line)) {
                out << line << '\n';
                ++printed;
            }
            return;
        }
        else {
            text = src;
        }
    }
	//Tekst u navodnicima ili nepostojeci fajl, tretiramo kao tekst
    istringstream iss(text);
    string line;
    int printed = 0;
    while (printed < m_n && getline(iss, line)) {
        out << line << '\n';
        ++printed;
    }
    if (printed == 0 && !text.empty()) out << text << '\n';
}

BatchCommand::BatchCommand(bool waitForEOF, bool fromFile, const string& payload)
    : m_waitForEOF(waitForEOF), m_fromFile(fromFile), m_payload(payload) {
}
