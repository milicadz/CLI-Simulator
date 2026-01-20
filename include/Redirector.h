#ifndef REDIRECTOR_H
#define REDIRECTOR_H

#include "Command.h"
#include <string>
#include <fstream>

using namespace std;

class OutputRedirector : public Command {
public:
    OutputRedirector(Command* command, const string& file, bool append);
    ~OutputRedirector();
    void execute(istream& in, ostream& out);
private:
    Command* m_command;
    string m_file;
    bool m_append;
};

class InputRedirector : public Command {
public:
    InputRedirector(Command* command, const string& file);
    ~InputRedirector();
    void execute(istream& in, ostream& out);
private:
    Command* m_command;
    string m_file;
};

#endif
