#ifndef EXECUTER_H
#define EXECUTER_H
#include "Analyzer.h"
#include "Command.h"
#include "Reader.h"
#include <filesystem>

using namespace std;

class Command;
class EchoCommand;
class WCCommand;
class TouchCommand;
class DateCommand;
class TimeCommand;
class PromptCommand;
class TruncateCommand;
class RMCommand;
class TRCommand;
class HeadCommand;
class BatchCommand;

class ExecuterForStdIO {
public:
    void executeCommand(Command* command);
    ~ExecuterForStdIO() {};
};

class ExecuterForPipe {
public:
    void executeCommand(Command* command, istream& in, ostream& out);
    ~ExecuterForPipe() {};
};

#endif
