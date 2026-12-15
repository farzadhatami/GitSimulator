#include "FileSystem.h"
#include "Repository.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>

int main() {
    try {
        FileSystem fileSystem;
        fileSystem.mkdir("project");
        fileSystem.cd("project");

        Repository repository(fileSystem.pwd());

        UserConfig userConfig;
        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");

        fileSystem.touch("base.txt");
        fileSystem.echo("base", "base.txt", false);
        repository.addFileToStaging("base.txt", fileSystem.cat("base.txt"));

        int baseCommitId =
            repository.createCommit("base commit", userConfig);

        repository.createBranch("feature");
        repository.checkoutBranch("feature", fileSystem);

        fileSystem.touch("feature.txt");
        fileSystem.echo("feature content", "feature.txt", false);
        repository.addFileToStaging(
            "feature.txt",
            fileSystem.cat("feature.txt")
        );

        int featureCommitId =
            repository.createCommit("feature commit", userConfig);

        repository.checkoutBranch("main", fileSystem);

        repository.fastForwardCurrentBranch(
            featureCommitId,
            fileSystem
        );

        if (repository.getHeadCommitId() != featureCommitId) {
            throw std::runtime_error("HEAD was not fast-forwarded.");
        }

        if (repository.getBranches().at("main").getCommitId() !=
            featureCommitId) {
            throw std::runtime_error("main branch pointer was not updated.");
        }

        if (!fileSystem.fileExistsByAbsolutePath("/project/feature.txt")) {
            throw std::runtime_error("Target file was not checked out.");
        }

        if (fileSystem.cat("feature.txt").at(0) != "feature content") {
            throw std::runtime_error("Target file content is incorrect.");
        }

        if (repository.getStagingArea() !=
            repository.getCommitHistory().at(featureCommitId).getSnapshot()) {
            throw std::runtime_error("Staging does not match target commit.");
        }

        bool backwardMoveRejected = false;

        try {
            repository.fastForwardCurrentBranch(
                baseCommitId,
                fileSystem
            );
        }
        catch (const std::exception&) {
            backwardMoveRejected = true;
        }

        if (!backwardMoveRejected) {
            throw std::runtime_error(
                "Fast-forward accepted an ancestor as its target."
            );
        }

        std::cout << "All Repository fast-forward tests passed."
                  << std::endl;
        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
