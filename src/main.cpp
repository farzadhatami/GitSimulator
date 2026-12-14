#include "FileSystem.h"

#include <iostream>
#include <sstream>
#include <string>
#include <exception>

namespace {

std::string trim(const std::string& value) {
    const std::string whitespace = " \t\r\n";

    const std::size_t first = value.find_first_not_of(whitespace);

    if (first == std::string::npos) {
        return "";
    }

    const std::size_t last = value.find_last_not_of(whitespace);

    return value.substr(first, last - first + 1);
}

std::string readSingleArgument(std::istringstream& input) {
    std::string argument;
    std::string extra;

    if (!(input >> argument) || (input >> extra)) {
        throw std::runtime_error("Invalid number of arguments.");
    }

    return argument;
}

void executeEcho(
    FileSystem& fileSystem,
    const std::string& line,
    std::size_t commandEnd
) {
    std::string arguments = trim(line.substr(commandEnd));

    if (arguments.empty() || arguments[0] != '"') {
        throw std::runtime_error("Invalid echo syntax.");
    }

    const std::size_t closingQuote = arguments.find('"', 1);

    if (closingQuote == std::string::npos) {
        throw std::runtime_error("Missing closing quotation mark.");
    }

    const std::string content =
        arguments.substr(1, closingQuote - 1);

    std::string remaining = trim(arguments.substr(closingQuote + 1));

    std::istringstream input(remaining);

    std::string operation;
    std::string fileName;
    std::string extra;

    if (!(input >> operation >> fileName) || (input >> extra)) {
        throw std::runtime_error("Invalid echo syntax.");
    }

    if (operation != ">" && operation != ">>") {
        throw std::runtime_error("Invalid echo operator.");
    }

    fileSystem.echo(content, fileName, operation == ">>");
}

void executeCommand(FileSystem& fileSystem, const std::string& line) {
    std::istringstream input(line);

    std::string command;

    if (!(input >> command)) {
        return;
    }

    if (command == "pwd") {
        std::string extra;

        if (input >> extra) {
            throw std::runtime_error("pwd does not accept arguments.");
        }

        std::cout << fileSystem.pwd() << std::endl;
    }
    else if (command == "mkdir") {
        fileSystem.mkdir(readSingleArgument(input));
    }
    else if (command == "cd") {
        fileSystem.cd(readSingleArgument(input));
    }
    else if (command == "ls") {
        std::string extra;

        if (input >> extra) {
            throw std::runtime_error("ls does not accept arguments.");
        }

        const std::vector<std::string> entries = fileSystem.ls();

        for (std::size_t i = 0; i < entries.size(); ++i) {
            std::cout << entries[i] << std::endl;
        }
    }
    else if (command == "touch") {
        fileSystem.touch(readSingleArgument(input));
    }
    else if (command == "echo") {
        executeEcho(fileSystem, line, command.size());
    }
    else if (command == "cat") {
        const std::string fileName = readSingleArgument(input);
        const FileContent content = fileSystem.cat(fileName);

        for (std::size_t i = 0; i < content.size(); ++i) {
            std::cout << content[i] << std::endl;
        }
    }
    else if (command == "rm") {
        fileSystem.rm(readSingleArgument(input));
    }
    else if (command == "exit") {
        std::string extra;

        if (input >> extra) {
            throw std::runtime_error("exit does not accept arguments.");
        }

        throw 0;
    }
    else {
        throw std::runtime_error("Unknown command: " + command);
    }
}

} // namespace

int main() {
    FileSystem fileSystem;
    std::string line;

    while (true) {
        std::cout << "$ ";
        std::cout.flush();

        if (!std::getline(std::cin, line)) {
            break;
        }

        try {
            executeCommand(fileSystem, line);
        }
        catch (int) {
            break;
        }
        catch (const std::exception& error) {
            std::cout << "Error: " << error.what() << std::endl;
        }
    }

    return 0;
}
