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
            gitEngine.listBranches();
        } catch (const std::exception&) {
            rejectedBeforeInit = true;
        }
        require(rejectedBeforeInit, "Branch listing should require initialization.");

        gitEngine.init();

        std::vector<std::string> branches = gitEngine.listBranches();
        require(
            branches.size() == 1 && branches[0] == "* main",
            "A new repository should list main as the current branch."
        );

        bool rejectedBeforeFirstCommit = false;
        try {
            gitEngine.createBranch("feature");
        } catch (const std::exception&) {
            rejectedBeforeFirstCommit = true;
        }
        require(
            rejectedBeforeFirstCommit,
            "Creating a branch before the first commit should fail."
        );

        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");
        fileSystem.touch("base.txt");
        fileSystem.echo("base", "base.txt", false);
        gitEngine.add("base.txt");
        gitEngine.commit("feat(test): create base commit");

        gitEngine.createBranch("feature-test");
        branches = gitEngine.listBranches();
        require(
            containsLine(branches, "* main") &&
            containsLine(branches, "  feature-test"),
            "Created branch was not listed correctly."
        );

        bool rejectedActiveDeletion = false;
        try {
            gitEngine.deleteBranch("main");
        } catch (const std::exception&) {
            rejectedActiveDeletion = true;
        }
        require(
            rejectedActiveDeletion,
            "Deleting the currently active branch should fail."
        );

        bool rejectedInvalidName = false;
        try {
            gitEngine.createBranch("invalid branch");
        } catch (const std::exception&) {
            rejectedInvalidName = true;
        }
        require(
            rejectedInvalidName,
            "Creating a branch with an invalid name should fail."
        );

        gitEngine.deleteBranch("feature-test");
        branches = gitEngine.listBranches();
        require(
            branches.size() == 1 && branches[0] == "* main",
            "Deleted branch should no longer be listed."
        );

        bool rejectedMissingDeletion = false;
        try {
            gitEngine.deleteBranch("missing");
        } catch (const std::exception&) {
            rejectedMissingDeletion = true;
        }
        require(
            rejectedMissingDeletion,
            "Deleting a nonexistent branch should fail."
        );

        std::cout << "All GitEngine branch tests passed." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
