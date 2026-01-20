#include "Reader.h"
#include "Analyzer.h"
#include "Executer.h"
#include "Command.h"
#include <iostream>

using namespace std;

extern string g_prompt;

int main() {
    ConsoleReader reader;
    AnalyzerX analyzer(&reader);
    ExecuterForStdIO executer;

    while (!reader.endOfRead()) {
        cout << g_prompt;
        string commandLine = reader.getNextLine();
        Command* command = analyzer.parseIt(commandLine);
        if (command) {
            executer.executeCommand(command);
        }
    }

    return 0;
}
