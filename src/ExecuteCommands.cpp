#include "Analyzer.h"
#include "Command.h"
#include "Executer.h"
#include "Reader.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <string>
#include <filesystem>

using namespace std;

void ExecuterForStdIO::executeCommand(Command* command) {
    command->execute(cin, cout);
    delete command;
}

void ExecuterForPipe::executeCommand(Command* command, istream& in, ostream& out) {
    command->execute(in, out);
    delete command;
}
