#include "FileSystem.h"
#include "GitEngine.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

bool containsLine(
    const std::vector<std::string>& lines,
    const std::string& expected
) {
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i] == expected) {
            return true;
        }
    }
    return false;
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

} // namespace

int main() {
    try {
        FileSystem fileSystem;
        UserConfig userConfig;
        GitEngine gitEngine(fileSystem, userConfig);

        bool rejectedBeforeInit = false;
        try {
            gitEngine.status();
        } catch (const std::exception&) {
            rejectedBeforeInit = true;
        }
        require(rejectedBeforeInit, "Git status should require initialization.");

        fileSystem.mkdir("project");
        fileSystem.cd("project");
        gitEngine.init();

        require(gitEngine.isInitialized(), "Repository was not initialized.");

        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");

        fileSystem.touch("first.txt");
        fileSystem.echo("version 1", "first.txt", false);
        gitEngine.add("first.txt");

        std::vector<std::string> status = gitEngine.status();
        require(
            containsLine(status, "  new file: first.txt"),
            "Staged new file was not reported by status."
        );

        int firstCommit = gitEngine.commit("first commit");
        require(firstCommit == 1, "First commit ID should be 1.");

        status = gitEngine.status();
        require(
            containsLine(status, "nothing to commit, working tree clean"),
            "Working tree should be clean after commit."
        );

        fileSystem.echo("version 2", "first.txt", false);
        status = gitEngine.status();
        require(
            containsLine(status, "  modified: first.txt"),
            "Unstaged modification was not reported."
        );

        gitEngine.add(".");
        status = gitEngine.status();
        require(
            containsLine(status, "  modified: first.txt"),
            "Staged modification was not reported."
        );

        int secondCommit = gitEngine.commit("update first file");
        require(secondCommit == 2, "Second commit ID should be 2.");

        std::vector<std::string> history = gitEngine.log();
        require(
            containsLine(history, "Message: update first file"),
            "Latest commit is missing from log."
        );
        require(
            containsLine(history, "Message: first commit"),
            "First commit is missing from log."
        );

        fileSystem.mkdir("nested");
        fileSystem.cd("nested");
        fileSystem.touch("inside.txt");
        fileSystem.echo("nested content", "inside.txt", false);
        gitEngine.add(".");

        status = gitEngine.status();
        require(
            containsLine(status, "  new file: nested/inside.txt"),
            "Nested file path was not converted to repository-relative form."
        );

        fileSystem.cd("..");
        fileSystem.rm("first.txt");
        gitEngine.add("first.txt");
        status = gitEngine.status();
        require(
            containsLine(status, "  deleted: first.txt"),
            "Staged deletion was not reported by status."
        );
        require(
            gitEngine.commit("delete first file") == 3,
            "Third commit ID should be 3."
        );

        fileSystem.cd("nested");
        fileSystem.echo("modified but not staged", "inside.txt", false);
        gitEngine.add("inside.txt");
        gitEngine.reset("inside.txt");

        status = gitEngine.status();
        require(
            !containsLine(status, "Changes to be committed:"),
            "Reset should remove the selected file from staging."
        );
        require(
            containsLine(status, "Changes not staged for commit:") &&
            containsLine(status, "  modified: nested/inside.txt"),
            "Reset should preserve the working-directory modification."
        );
        require(
            fileSystem.cat("inside.txt").at(0) == "modified but not staged",
            "Reset must not modify the working-directory file."
        );
        fileSystem.cd("..");

        fileSystem.touch("untracked.txt");
        status = gitEngine.status();
        require(
            containsLine(status, "  untracked.txt"),
            "Untracked file was not reported by status."
        );

        std::cout << "All GitEngine core tests passed." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
