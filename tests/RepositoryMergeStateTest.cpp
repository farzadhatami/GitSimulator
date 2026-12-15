#include "FileSystem.h"
#include "Repository.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>
#include <vector>

int main() {
    try {
        FileSystem fileSystem;
        fileSystem.mkdir("project");
        fileSystem.cd("project");

        Repository repository(fileSystem.pwd());

        UserConfig userConfig;
        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");

        fileSystem.touch("a.txt");
        fileSystem.echo("base", "a.txt", false);
        repository.addFileToStaging("a.txt", fileSystem.cat("a.txt"));

        int baseCommitId =
            repository.createCommit("base commit", userConfig);

        repository.createBranch("feature");
        repository.checkoutBranch("feature", fileSystem);

        fileSystem.echo("feature version", "a.txt", false);
        repository.addFileToStaging("a.txt", fileSystem.cat("a.txt"));

        int featureCommitId =
            repository.createCommit("feature change", userConfig);

        repository.checkoutBranch("main", fileSystem);

        fileSystem.echo("main version", "a.txt", false);
        repository.addFileToStaging("a.txt", fileSystem.cat("a.txt"));

        int mainCommitId =
            repository.createCommit("main change", userConfig);

        std::vector<std::string> conflicts;
        conflicts.push_back("a.txt");

        repository.beginMerge(featureCommitId, conflicts);

        if (!repository.isMergeInProgress()) {
            throw std::runtime_error(
                "Merge state was not started."
            );
        }

        if (repository.getUnresolvedConflicts().size() != 1) {
            throw std::runtime_error(
                "Unresolved conflict was not recorded."
            );
        }

        bool checkoutBlocked = false;
        try {
            repository.checkoutBranch("feature", fileSystem);
        }
        catch (const std::exception&) {
            checkoutBlocked = true;
        }

        if (!checkoutBlocked) {
            throw std::runtime_error(
                "Checkout was not blocked during merge."
            );
        }

        bool commitBlocked = false;
        try {
            repository.createCommit("premature merge commit", userConfig);
        }
        catch (const std::exception&) {
            commitBlocked = true;
        }

        if (!commitBlocked) {
            throw std::runtime_error(
                "Commit was not blocked while conflicts remained."
            );
        }

        FileContent resolvedContent;
        resolvedContent.push_back("resolved content");
        repository.addFileToStaging("a.txt", resolvedContent);

        if (!repository.getUnresolvedConflicts().empty()) {
            throw std::runtime_error(
                "Adding a conflicted file did not resolve its conflict."
            );
        }

        int mergeCommitId =
            repository.createCommit("merge feature", userConfig);

        const Commit& mergeCommit =
            repository.getCommitHistory().at(mergeCommitId);

        const std::vector<int>& parents = mergeCommit.getParentIds();

        if (parents.size() != 2 ||
            parents[0] != mainCommitId ||
            parents[1] != featureCommitId) {
            throw std::runtime_error(
                "Merge commit does not have the expected two parents."
            );
        }

        if (repository.isMergeInProgress()) {
            throw std::runtime_error(
                "Merge state was not cleared after merge commit."
            );
        }

        if (repository.getHeadCommitId() != mergeCommitId) {
            throw std::runtime_error(
                "HEAD was not updated to the merge commit."
            );
        }

        if (baseCommitId != 1) {
            throw std::runtime_error(
                "Unexpected initial commit ID."
            );
        }

        std::cout << "All Repository merge-state tests passed."
                  << std::endl;
        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
