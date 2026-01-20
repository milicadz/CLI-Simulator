#ifndef ANALYZER_H
#define ANALYZER_H

#include "Reader.h"
#include <string>

using namespace std;

class Command;

class AnalyzerX {
private:
    Reader* m_reader;

public:
    AnalyzerX(Reader* reader);
    Command* parseIt(string& line);
    bool validateCommand(const string& line);
};
#endif
