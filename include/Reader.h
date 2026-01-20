#ifndef READER_H
#define READER_H

#include <iostream>
#include <fstream>
#include <string>

using namespace std;

class Reader {
public:
    Reader();
    virtual ~Reader();
    virtual string getNextLine() = 0;
    virtual bool endOfRead() = 0;
    virtual void writeWarnings(const string& commandLine, size_t errorPos) = 0;
};

class FileReader : public Reader {
private:
    ifstream* m_input;
    string filepath;

public:
    FileReader(string filepath);
    ~FileReader();
    string getNextLine();
    bool endOfRead();
    void writeWarnings(const string& commandLine, size_t errorPos);
};

class ConsoleReader : public Reader {
public:
    ConsoleReader() {}
    ~ConsoleReader() {}
    string getNextLine();
    bool endOfRead();
    void writeWarnings(const string& commandLine, size_t errorPos);
};

#endif
