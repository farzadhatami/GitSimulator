#include "FileSystem.h"
#include "GitEngine.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>
#include <string>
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

bool checkoutFails(GitEngine& gitEngine, const std::string& target) {
    try {
        gitEngine.checkout(target);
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
            checkoutFails(gitEngine, "main"),
            "Checkout before initialization should fail."
        );

        fileSystem.mkdir("project");
        fileSystem.cd("project");
        gitEngine.init();
        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");

        fileSystem.touch("base.txt");
        fileSystem.echo("version 1", "base.txt", false);
        gitEngine.add("base.txt");
        const int firstCommit = gitEngine.commit("first commit");

        gitEngine.createBranch("feature");
        require(
            gitEngine.checkout("feature") == "Switched to branch 'feature'",
            "Checkout should switch to the requested branch."
        );

        fileSystem.echo("version 2", "base.txt", false);
        gitEngine.add("base.txt");
        gitEngine.commit("update base file");

        fileSystem.touch("target-only.txt");
        fileSystem.echo("feature file", "target-only.txt", false);
        gitEngine.add("target-only.txt");
        gitEngine.commit("add feature file");

        require(
            gitEngine.checkout("main") == "Switched to branch 'main'",
            "Checkout should switch back to main."
        );
        require(
            fileSystem.cat("base.txt").at(0) == "version 1",
            "Branch checkout should restore the target commit snapshot."
        );
        require(
            !fileSystem.fileExistsByAbsolutePath("/project/target-only.txt"),
            "Branch checkout should remove tracked files absent from target."
        );

        fileSystem.touch("safe-untracked.txt");
        fileSystem.echo("keep me", "safe-untracked.txt", false);
        require(
            gitEngine.checkout("feature") == "Switched to branch 'feature'",
            "Checkout to feature should succeed with a non-colliding untracked file."
        );
        require(
            fileSystem.cat("safe-untracked.txt").at(0) == "keep me",
            "Checkout must preserve non-colliding untracked files."
        );

        require(
            gitEngine.checkout(std::to_string(firstCommit)) ==
                "HEAD is now at " + std::to_string(firstCommit),
            "Checkout by commit ID should enter detached HEAD."
        );
        require(
            containsLine(
                gitEngine.status(),
                "HEAD detached at " + std::to_string(firstCommit)
            ),
            "Status should report detached HEAD."
        );
        require(
            fileSystem.cat("base.txt").at(0) == "version 1",
            "Detached checkout should restore the selected commit."
        );

        bool detachedCommitRejected = false;
        try {
            gitEngine.commit("must not be committed");
        } catch (const std::exception&) {
            detachedCommitRejected = true;
        }
        require(
            detachedCommitRejected,
            "Commits must be rejected while HEAD is detached."
        );

        require(
            gitEngine.checkout("feature") == "Switched to branch 'feature'",
            "Checking out a branch should leave detached HEAD."
        );

        fileSystem.echo("local modification", "base.txt", false);
        require(
            checkoutFails(gitEngine, "main"),
            "Checkout must reject unstaged modifications."
        );
        require(
            fileSystem.cat("base.txt").at(0) == "local modification",
            "Rejected checkout must preserve unstaged working changes."
        );
        fileSystem.echo("version 2", "base.txt", false);

        fileSystem.echo("staged modification", "base.txt", false);
        gitEngine.add("base.txt");
        require(
            checkoutFails(gitEngine, "main"),
            "Checkout must reject staged changes."
        );
        gitEngine.reset("base.txt");
        fileSystem.echo("version 2", "base.txt", false);

        require(
            gitEngine.checkout("main") == "Switched to branch 'main'",
            "Checkout should succeed after restoring a clean working tree."
        );
        fileSystem.touch("target-only.txt");
        fileSystem.echo("untracked data", "target-only.txt", false);
        require(
            checkoutFails(gitEngine, "feature"),
            "Checkout must reject an untracked file that would be overwritten."
        );
        require(
            fileSystem.cat("target-only.txt").at(0) == "untracked data",
            "Rejected checkout must preserve the colliding untracked file."
        );

        fileSystem.rm("target-only.txt");
        require(
            gitEngine.checkout("feature") == "Switched to branch 'feature'",
            "Checkout should succeed after removing the untracked collision."
        );
        require(
            gitEngine.checkout("feature") == "Already on 'feature'",
            "Checkout to the current branch should report Already on."
        );

        require(
            checkoutFails(gitEngine, "missing-branch") &&
            checkoutFails(gitEngine, "999999"),
            "Checkout should reject unknown branch names and commit IDs."
        );

        std::cout << "All GitEngine checkout tests passed." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
