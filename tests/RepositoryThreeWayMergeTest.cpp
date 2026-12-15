#include "FileSystem.h"
#include "Repository.h"
#include "UserConfig.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <vector>

static void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    try {
        FileSystem fileSystem;
        fileSystem.mkdir("project");
        fileSystem.cd("project");

        Repository repository(fileSystem.pwd());

        UserConfig userConfig;
        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");

        fileSystem.touch("shared.txt");
        fileSystem.echo("base first", "shared.txt", false);
        fileSystem.echo("base second", "shared.txt", true);
        repository.addFileToStaging("shared.txt", fileSystem.cat("shared.txt"));

        fileSystem.touch("conflict.txt");
        fileSystem.echo("base conflict", "conflict.txt", false);
        repository.addFileToStaging(
            "conflict.txt",
            fileSystem.cat("conflict.txt")
        );

        fileSystem.touch("modify-delete.txt");
        fileSystem.echo("original", "modify-delete.txt", false);
        repository.addFileToStaging(
            "modify-delete.txt",
            fileSystem.cat("modify-delete.txt")
        );

        int baseId = repository.createCommit("base", userConfig);
        repository.createBranch("feature");
        repository.checkoutBranch("feature", fileSystem);

        FileContent featureShared;
        featureShared.push_back("base first");
        featureShared.push_back("feature second");
        fileSystem.writeFileByAbsolutePath("/project/shared.txt", featureShared);
        repository.addFileToStaging("shared.txt", featureShared);

        fileSystem.echo("feature conflict", "conflict.txt", false);
        repository.addFileToStaging(
            "conflict.txt",
            fileSystem.cat("conflict.txt")
        );

        fileSystem.removeFileByAbsolutePath("/project/modify-delete.txt");
        repository.stageFileDeletion("modify-delete.txt");

        fileSystem.touch("feature-only.txt");
        fileSystem.echo("feature file", "feature-only.txt", false);
        repository.addFileToStaging(
            "feature-only.txt",
            fileSystem.cat("feature-only.txt")
        );

        int featureId = repository.createCommit("feature changes", userConfig);

        repository.checkoutBranch("main", fileSystem);

        FileContent mainShared;
        mainShared.push_back("main first");
        mainShared.push_back("base second");
        fileSystem.writeFileByAbsolutePath("/project/shared.txt", mainShared);
        repository.addFileToStaging("shared.txt", mainShared);

        fileSystem.echo("main conflict", "conflict.txt", false);
        repository.addFileToStaging(
            "conflict.txt",
            fileSystem.cat("conflict.txt")
        );

        fileSystem.touch("modify-delete.txt");
        fileSystem.echo("modified on main", "modify-delete.txt", false);
        repository.addFileToStaging(
            "modify-delete.txt",
            fileSystem.cat("modify-delete.txt")
        );

        fileSystem.touch("main-only.txt");
        fileSystem.echo("main file", "main-only.txt", false);
        repository.addFileToStaging(
            "main-only.txt",
            fileSystem.cat("main-only.txt")
        );

        int mainId = repository.createCommit("main changes", userConfig);

        require(
            repository.findCommonAncestorCommit(mainId, featureId) == baseId,
            "Common ancestor was not identified correctly."
        );

        std::vector<std::string> conflicts;
        std::vector<std::string> modifyDeleteConflicts;

        FileSnapshot merged = repository.buildMergeSnapshot(
            baseId,
            featureId,
            "feature",
            conflicts,
            modifyDeleteConflicts
        );

        require(
            merged.at("shared.txt").size() == 2 &&
            merged.at("shared.txt")[0] == "main first" &&
            merged.at("shared.txt")[1] == "feature second",
            "Non-overlapping line changes were not merged."
        );

        require(
            merged.find("feature-only.txt") != merged.end() &&
            merged.find("main-only.txt") != merged.end(),
            "Files added on separate branches were not both retained."
        );

        require(
            merged.find("modify-delete.txt") != merged.end() &&
            merged.at("modify-delete.txt")[0] == "modified on main",
            "Modified version was not retained for modify/delete conflict."
        );

        require(
            std::find(conflicts.begin(), conflicts.end(), "conflict.txt") !=
                conflicts.end(),
            "Content conflict was not reported."
        );

        require(
            std::find(
                modifyDeleteConflicts.begin(),
                modifyDeleteConflicts.end(),
                "modify-delete.txt"
            ) != modifyDeleteConflicts.end(),
            "Modify/delete conflict was not reported separately."
        );

        const FileContent& conflictContent = merged.at("conflict.txt");
        require(
            conflictContent.size() >= 5 &&
            conflictContent[0] == "<<<<<<< HEAD" &&
            conflictContent[2] == "=======" &&
            conflictContent[4] == ">>>>>>> feature",
            "Conflict markers were not generated in the required format."
        );

        require(
            repository.getHeadCommitId() == mainId &&
            !repository.isMergeInProgress(),
            "Building a merge snapshot unexpectedly changed repository state."
        );

        // A path added independently on both branches must conflict when
        // the two added files have different contents, even if one is a
        // prefix of the other.
        FileSystem addedFileSystem;
        addedFileSystem.mkdir("added-file-project");
        addedFileSystem.cd("added-file-project");

        Repository addedFileRepository(addedFileSystem.pwd());
        UserConfig addedFileUser;
        addedFileUser.setUserName("Mohammad");
        addedFileUser.setUserEmail("mohammad@example.com");

        addedFileSystem.touch("base.txt");
        addedFileSystem.echo("base", "base.txt", false);
        addedFileRepository.addFileToStaging(
            "base.txt",
            addedFileSystem.cat("base.txt")
        );
        const int addedFileBaseId =
            addedFileRepository.createCommit("base", addedFileUser);

        addedFileRepository.createBranch("feature");
        addedFileRepository.checkoutBranch("feature", addedFileSystem);
        addedFileSystem.touch("same-added.txt");
        addedFileSystem.echo("common", "same-added.txt", false);
        addedFileSystem.echo("feature extra", "same-added.txt", true);
        addedFileRepository.addFileToStaging(
            "same-added.txt",
            addedFileSystem.cat("same-added.txt")
        );
        const int addedFileFeatureId =
            addedFileRepository.createCommit("feature add", addedFileUser);

        addedFileRepository.checkoutBranch("main", addedFileSystem);
        addedFileSystem.touch("same-added.txt");
        addedFileSystem.echo("common", "same-added.txt", false);
        addedFileRepository.addFileToStaging(
            "same-added.txt",
            addedFileSystem.cat("same-added.txt")
        );
        addedFileRepository.createCommit("main add", addedFileUser);

        std::vector<std::string> addedFileConflicts;
        std::vector<std::string> addedFileModifyDeleteConflicts;
        FileSnapshot addedFileMerge = addedFileRepository.buildMergeSnapshot(
            addedFileBaseId,
            addedFileFeatureId,
            "feature",
            addedFileConflicts,
            addedFileModifyDeleteConflicts
        );

        require(
            std::find(
                addedFileConflicts.begin(),
                addedFileConflicts.end(),
                "same-added.txt"
            ) != addedFileConflicts.end(),
            "Different contents added at the same path must conflict."
        );
        require(
            addedFileMerge.at("same-added.txt").front() == "<<<<<<< HEAD" &&
            addedFileMerge.at("same-added.txt").back() == ">>>>>>> feature",
            "A conflict for independently added files must contain markers."
        );

        std::cout << "All Repository three-way merge planning tests passed."
                  << std::endl;
        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
