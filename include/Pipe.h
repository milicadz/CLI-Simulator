#ifndef PIPE_H
#define PIPE_H

#include <iostream>
#include <string>
#include <sstream>

using namespace std;

class Pipe {
public:
    Pipe();
    ~Pipe();
    //Funkcija ispod parsira cevovod, rezultat smesta u niz komandi, vraca broj komandi
    int splitPipeCommands(const string& line, stringstream& cmdsStream);
    bool validateSegments(int nCmds, const string* segments);
    bool executeEveryCommand(int nCmds,
        stringstream& cmdsStream,
        const string& inputFile,
        const string& finalOutputFile,
        bool appendFinal); // Izvrsava svaku komandu u cevovodu

private:
    int max_pipe_cmds;
};

#endif
