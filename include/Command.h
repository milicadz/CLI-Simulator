#ifndef COMMAND_H
#define COMMAND_H
#include "Analyzer.h"

using namespace std;

//Globalni prompt (definisan u Main.cpp)
extern string g_prompt;

class Command {
public:
    virtual void execute(istream& in, ostream& out) = 0; // Osnovna funkcionalnost svake komande 
    virtual ~Command() {}
};

class EchoCommand : public Command {
public:
    EchoCommand(string text, bool waitForEOF = false);
    void execute(istream& in, ostream& out) override;
private:
    string m_text;
    bool m_waitForEOF;
    void handleMultiLineInput(istream& in, ostream& out);
    void handleOneLineInput(string text, ostream& out);
};

class TimeCommand : public Command {
public:
    void execute(istream& in, ostream& out);
};

class DateCommand : public Command {
public:
    void execute(istream& in, ostream& out);
};

class WCCommand : public Command {
public:
    WCCommand(string text, bool countWords, bool countChars, bool waitForEOF = false);
    void execute(istream& in, ostream& out) override;
private:
    string m_text;
    bool m_waitForEOF;
    bool m_countWords;
    bool m_countChars;
    void handleMultiLineInput(istream& in, ostream& out);
    void handleOneLineInput(ostream& out);
};

class TouchCommand : public Command {
public:
    TouchCommand(string filename);
    void execute(istream& in, ostream& out);
private:
    string m_filename;
};

class PromptCommand : public Command {
public:
    PromptCommand(bool fileNameExists = false, string fileName = "", string name = "");
    void execute(istream& in, ostream& out);
private:
    bool m_fileExists;
    string m_fileName;
    string m_name;
};

class TruncateCommand : public Command {
public:
    TruncateCommand(string filename);
    void execute(istream& in, ostream& out);
private:
    string m_filename;
};

class RMCommand : public Command {
public:
    RMCommand(string filename);
    void execute(istream& in, ostream& out);
private:
    string m_filename;
};

class TRCommand : public Command {
public:
    TRCommand(const string& a1 = "", const string& a2 = "", const string& a3 = "", int count = 0, bool wait = false);
    void execute(istream& in, ostream& out) override;
private:
    string m_arg1, m_arg2, m_arg3;
    int m_argCount = 0;
    bool m_waitForEOF = false;
    string m_text;
    void handleMultiLineInput(istream& in, ostream& out);
    void handleOneLineInput(istream& in, ostream& out);
};

class HeadCommand : public Command {
public:
    HeadCommand(int n, const string& source, int argCount, bool waitForEOF);
    void execute(istream& in, ostream& out) override;
private:
    int m_n = 0;
    string m_source;
    int m_argCount = 0;
    bool m_waitForEOF = false;
    void handleMultiLineInput(istream& in, ostream& out);
    void handleOneLineInput(istream& in, ostream& out);
};

class BatchCommand : public Command {
public:
    BatchCommand(bool waitForEOF, bool fromFile, const string& payload);
    void execute(istream& in, ostream& out) override;
private:
    bool m_waitForEOF = false;
    bool m_fromFile = false;
	string m_payload;//Ili ime fajla ili jedna komandna linija, ako je m_fromFile true onda je ime fajla
};

#endif
