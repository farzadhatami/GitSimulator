#include "FileSystem.h"
#include "GitEngine.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool diffFails(
    GitEngine& gitEngine,
    const std::string& fileName
) {
    try {
        gitEngine.diff(fileName);
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

} // namespace

int main() {
    try {
        FileSystem fileSystem;
        UserConfig userConfig;
        GitEngine gitEngine(fileSystem, userConfig);

        require(
            diffFails(gitEngine, "tracked.txt"),
            "Diff before repository initialization should fail."
        );

        fileSystem.mkdir("project");
        fileSystem.cd("project");
        gitEngine.init();

        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");

        fileSystem.touch("tracked.txt");
        fileSystem.echo("first line", "tracked.txt", false);
        fileSystem.echo("second line", "tracked.txt", true);
        gitEngine.add("tracked.txt");
        gitEngine.commit("initial tracked file");

        // The working copy is compared with the staged copy, not HEAD.
        fileSystem.echo("changed first line", "tracked.txt", false);
        fileSystem.echo("new last line", "tracked.txt", true);

        std::vector<std::string> expected;
        expected.push_back("Line 1:");
        expected.push_back("- first line");
        expected.push_back("+ changed first line");
        expected.push_back("Line 2:");
        expected.push_back("- second line");
        expected.push_back("+ new last line");

        require(
            gitEngine.diff("tracked.txt") == expected,
            "Diff should report line-by-line staged and working differences."
        );

        // Once the working copy is staged, no differences remain.
        gitEngine.add("tracked.txt");
        require(
            gitEngine.diff("tracked.txt").empty(),
            "Diff should return an empty result when staged and working copies match."
        );

        fileSystem.touch("untracked.txt");
        require(
            diffFails(gitEngine, "untracked.txt"),
            "Diff on an untracked file should fail."
        );
        require(
            diffFails(gitEngine, "missing.txt"),
            "Diff on a missing file should fail."
        );
        require(
            diffFails(gitEngine, "folder/tracked.txt"),
            "Diff should accept only a file name in the current directory."
        );

        fileSystem.mkdir("nested");
        fileSystem.cd("nested");
        fileSystem.touch("nested.txt");
        fileSystem.echo("nested original", "nested.txt", false);
        gitEngine.add("nested.txt");
        gitEngine.commit("add nested file");
        fileSystem.echo("nested modified", "nested.txt", false);

        std::vector<std::string> nestedExpected;
        nestedExpected.push_back("Line 1:");
        nestedExpected.push_back("- nested original");
        nestedExpected.push_back("+ nested modified");

        require(
            gitEngine.diff("nested.txt") == nestedExpected,
            "Diff should resolve the file relative to the current directory inside the repository."
        );

        std::cout << "All GitEngine diff tests passed." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
