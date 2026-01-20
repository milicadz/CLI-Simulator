#include "Redirector.h"
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>

using namespace std;

OutputRedirector::OutputRedirector(Command* command, const string& file, bool append)
    : m_command(command), m_file(file), m_append(append) {
}

OutputRedirector::~OutputRedirector() {
    delete m_command;
}

void OutputRedirector::execute(istream& in, ostream& out) {
    ios_base::openmode mode = ios::out | (m_append ? ios::app : ios::trunc);
    {
        ofstream fout(m_file, mode);
        if (!fout.is_open()) {
            out << "Greska: Ne moze da se otvori izlazni fajl " << m_file << "\n";
            return;
        }
        m_command->execute(in, fout);
    }
    if (!m_append) {
        ifstream inFile(m_file, ios::binary);
        if (inFile.is_open()) {
            string content((istreambuf_iterator<char>(inFile)), istreambuf_iterator<char>());
            inFile.close();

            if (!content.empty()) {
                bool changed = false;
                if (content.size() >= 2 && content[content.size() - 2] == '\r' && content.back() == '\n') {
                    content.erase(content.end() - 2, content.end());
                    changed = true;
                }
                else if (content.back() == '\n' || content.back() == '\r') {
                    content.pop_back();
                    changed = true;
                }
                if (changed) {
                    ofstream rewrite(m_file, ios::binary | ios::trunc);
                    if (rewrite.is_open()) {
                        rewrite.write(content.data(), static_cast<std::streamsize>(content.size()));
                    }
                }
            }
        }
    }
}

InputRedirector::InputRedirector(Command* command, const string& file)
    : m_command(command), m_file(file) {
}

InputRedirector::~InputRedirector() {
    delete m_command;
}

void InputRedirector::execute(istream& in, ostream& out) {
    ifstream fin(m_file);
    if (!fin.is_open()) {
        out << "Greska: Ne moze da se otvori ulazni fajl: " << m_file << "\n";
        return;
    }
    m_command->execute(fin, out);
}
