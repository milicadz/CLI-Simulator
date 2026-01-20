#include "Reader.h"
#include <iostream>
#include <fstream>
#include <cctype> //Zbog isalnum

using namespace std;

Reader::Reader() {}

Reader::~Reader() {}

FileReader::FileReader(string filepath) {
    this->filepath = filepath;
    m_input = new ifstream(filepath);//Input file stream za citanje iz fajla
}

FileReader::~FileReader() {
    if (m_input->is_open()) {
        m_input->close();
    }
    delete m_input;
}

// Dobij sledecu liniju fajla
string FileReader::getNextLine() {
    string line;
    getline(*m_input, line);
    return line;
}

//Kada dodjemo do eofa bice kraj citanja fajla
bool FileReader::endOfRead() {
    return m_input->eof();
}

void FileReader::writeWarnings(const string& commandLine, size_t) {
    ofstream outputFile(filepath, ios::app); //Rezim rada za otvaranje fajla u append modu

    if (outputFile.is_open()) {
        outputFile << "Greska-neocekivani karakteri\n";
        outputFile << commandLine << '\n';

		string markerLine(commandLine.size(), ' ');//Prazna linija za markere
        bool insideQuotes = false; 

        for (size_t i = 0; i < commandLine.size(); ++i) {
            char c = commandLine[i];

            if (c == '"') {
                insideQuotes = !insideQuotes;
                continue;//Ne markiramo znak navoda
            }

            if (!insideQuotes) {
                // Validiramo samo znakove van navodnika
                if (!isalnum(c) && c != ' ' && c != '-' && c != '=' && c != '"') {
                    markerLine[i] = '^';// Oznacavamo nevalidan karakter
                }
            }
        }

        outputFile << markerLine << '\n';
        outputFile.close();
    }
    else {
        cout << "Neuspesno otvoren fajl " << endl;
    }
}

string ConsoleReader::getNextLine() {
    string line;
    getline(cin, line);
    return line;
}

// Kraj citanja konzole
bool ConsoleReader::endOfRead() {
    return cin.eof();
}

void ConsoleReader::writeWarnings(const string& commandLine, size_t) {
    cout << "Greska-neocekivani karakteri" << endl;
    cout << commandLine << endl;

    string markerLine(commandLine.size(), ' '); //Inicijalizujemo praznu liniju za markere
    bool insideQuotes = false;

    for (size_t i = 0; i < commandLine.size(); ++i) {
        char c = commandLine[i];

        if (c == '"') {
            insideQuotes = !insideQuotes;
            continue;//Ne markiramo navodnik
        }

        if (!insideQuotes) {
            if (!isalnum(c) && c != ' ' && c != '-' && c != '=' && c != '"') {
                markerLine[i] = '^';
            }
        }
    }

    cout << markerLine << endl;//Prikaz linije s markerima
}
