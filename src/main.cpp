#include "FileSystem.h"
#include "GitEngine.h"
#include "UserConfig.h"

#include <iostream>
#include <sstream>
#include <string>
#include <exception>
#include <vector>
#include <stdexcept>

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

std::string readQuotedArgument(std::istringstream& input) {
    input >> std::ws;

    char openingQuote = '\0';
    if (!input.get(openingQuote) || openingQuote != '"') {
        throw std::runtime_error("Expected a quoted argument.");
    }

    std::string value;
    if (!std::getline(input, value, '"')) {
        throw std::runtime_error("Missing closing quotation mark.");
    }

    input >> std::ws;
    if (!input.eof()) {
        throw std::runtime_error("Unexpected extra arguments.");
    }

    return value;
}

void printLines(const std::vector<std::string>& lines) {
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::cout << lines[i] << std::endl;
    }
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

    const std::string content = arguments.substr(1, closingQuote - 1);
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

void executeGitCommand(
    GitEngine& gitEngine,
    UserConfig& userConfig,
    const std::string& line
) {
    std::istringstream input(line);
    std::string gitToken;
    std::string command;

    input >> gitToken >> command;

    if (gitToken != "git" || command.empty()) {
        throw std::runtime_error("Invalid git command.");
    }

    if (command == "config") {
        std::string key;
        if (!(input >> key)) {
            throw std::runtime_error("Usage: git config user.name|user.email \"value\"");
        }

        const std::string value = readQuotedArgument(input);
        if (key == "user.name") {
            userConfig.setUserName(value);
        } else if (key == "user.email") {
            userConfig.setUserEmail(value);
        } else {
            throw std::runtime_error("Unsupported configuration key: " + key);
        }
    }
    else if (command == "init") {
        std::string extra;
        if (input >> extra) {
            throw std::runtime_error("git init does not accept arguments.");
        }
        gitEngine.init();
        std::cout << "Initialized empty Git repository in "
                  << "virtual path " << "(current directory)" << std::endl;
    }
    else if (command == "add") {
        gitEngine.add(readSingleArgument(input));
    }
    else if (command == "reset") {
        gitEngine.reset(readSingleArgument(input));
    }
    else if (command == "commit") {
        std::string option;
        if (!(input >> option) || option != "-m") {
            throw std::runtime_error("Usage: git commit -m \"message\"");
        }

        const std::string message = readQuotedArgument(input);

        if (gitEngine.isDetachedHead()) {
            throw std::runtime_error(
                "Cannot commit while in detached HEAD state."
            );
        }

        const std::vector<std::string> beforeCommit = gitEngine.status();
        bool hasStagedChanges = false;
        bool isClean = false;

        for (std::size_t i = 0; i < beforeCommit.size(); ++i) {
            if (beforeCommit[i] == "Staged changes:") {
                hasStagedChanges = true;
            }
            if (beforeCommit[i] == "nothing to commit, working tree clean") {
                isClean = true;
            }
        }

        bool mergeInProgress = false;
        for (std::size_t i = 0; i < beforeCommit.size(); ++i) {
            if (beforeCommit[i] == "Merge in progress") {
                mergeInProgress = true;
                break;
            }
        }

        if (!hasStagedChanges && !mergeInProgress) {
            std::cout << (isClean ?
                "nothing to commit, working tree clean" :
                "no changes added to commit") << std::endl;
            return;
        }

        const int commitId = gitEngine.commit(message);
        std::cout << "[" << gitEngine.getCurrentBranchName() << " "
                  << commitId << "] " << message << std::endl;
    }
    else if (command == "branch") {
        std::string firstArgument;
        if (!(input >> firstArgument)) {
            printLines(gitEngine.listBranches());
            return;
        }

        if (firstArgument == "-d") {
            const std::string branchName = readSingleArgument(input);
            gitEngine.deleteBranch(branchName);
            std::cout << "Deleted branch " << branchName << std::endl;
            return;
        }

        std::string extra;
        if (input >> extra) {
            throw std::runtime_error(
                "Usage: git branch [branch-name] | git branch -d <branch-name>"
            );
        }

        gitEngine.createBranch(firstArgument);
        std::cout << "Created branch " << firstArgument << std::endl;
    }
    else if (command == "checkout") {
        const std::string target = readSingleArgument(input);
        std::cout << gitEngine.checkout(target) << std::endl;
    }
    else if (command == "diff") {
        printLines(gitEngine.diff(readSingleArgument(input)));
    }
    else if (command == "merge") {
        printLines(gitEngine.merge(readSingleArgument(input)));
    }
    else if (command == "status") {
        std::string extra;
        if (input >> extra) {
            throw std::runtime_error("git status does not accept arguments.");
        }
        printLines(gitEngine.status());
    }
    else if (command == "log") {
        std::string extra;
        if (input >> extra) {
            throw std::runtime_error("git log does not accept arguments.");
        }

        const std::vector<std::string> history = gitEngine.log();
        if (history.size() == 1 && history[0] == "No commits yet.") {
            throw std::runtime_error("No commits yet.");
        }
        printLines(history);
    }
    else {
        throw std::runtime_error("Unknown git command: " + command);
    }
}

void executeCommand(
    FileSystem& fileSystem,
    GitEngine& gitEngine,
    UserConfig& userConfig,
    const std::string& line
) {
    std::istringstream input(line);
    std::string command;

    if (!(input >> command)) {
        return;
    }

    if (command == "git") {
        executeGitCommand(gitEngine, userConfig, line);
    }
    else if (command == "pwd") {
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
        printLines(fileSystem.ls());
    }
    else if (command == "touch") {
        fileSystem.touch(readSingleArgument(input));
    }
    else if (command == "echo") {
        executeEcho(fileSystem, line, command.size());
    }
    else if (command == "cat") {
        const FileContent content = fileSystem.cat(readSingleArgument(input));
        printLines(content);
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
    UserConfig userConfig;
    GitEngine gitEngine(fileSystem, userConfig);
    std::string line;

    while (true) {
        std::cout << "$ ";
        std::cout.flush();

        if (!std::getline(std::cin, line)) {
            break;
        }

        try {
            executeCommand(fileSystem, gitEngine, userConfig, line);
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
