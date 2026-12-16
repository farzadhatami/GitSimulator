#include "FileSystem.h"
#include "Repository.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>
#include <vector>

static void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

static UserConfig configuredUser() {
    UserConfig user;
    user.setUserName("Mohammad");
    user.setUserEmail("mohammad@example.com");
    return user;
}

static FileContent oneLine(const std::string& line) {
    FileContent content;
    content.push_back(line);
    return content;
}

int main() {
    try {
        UserConfig user = configuredUser();

        // Fast-forward and already-up-to-date cases.
        {
            FileSystem fs;
            fs.mkdir("fast-forward");
            fs.cd("fast-forward");
            Repository repository(fs.pwd());

            fs.touch("base.txt");
            fs.echo("base", "base.txt", false);
            repository.addFileToStaging("base.txt", fs.cat("base.txt"));
            repository.createCommit("base", user);

            repository.createBranch("feature");
            repository.checkoutBranch("feature", fs);

            fs.touch("feature.txt");
            fs.echo("feature", "feature.txt", false);
            repository.addFileToStaging("feature.txt", fs.cat("feature.txt"));
            int featureCommit = repository.createCommit("feature work", user);

            repository.checkoutBranch("main", fs);

            std::vector<std::string> conflicts;
            std::vector<std::string> modifyDelete;
            MergeResult result = repository.mergeBranch(
                "feature", fs, user, conflicts, modifyDelete
            );

            require(
                result == MergeResult::FAST_FORWARD,
                "Merge did not select fast-forward."
            );
            require(
                repository.getHeadCommitId() == featureCommit,
                "Fast-forward did not update HEAD."
            );
            require(
                fs.fileExistsByAbsolutePath("/fast-forward/feature.txt"),
                "Fast-forward did not restore the target file."
            );

            result = repository.mergeBranch(
                "feature", fs, user, conflicts, modifyDelete
            );
            require(
                result == MergeResult::ALREADY_UP_TO_DATE,
                "Already-up-to-date state was not detected."
            );
        }

        // Diverged branches with non-conflicting changes create a two-parent commit.
        {
            FileSystem fs;
            fs.mkdir("clean-merge");
            fs.cd("clean-merge");
            Repository repository(fs.pwd());

            fs.touch("base.txt");
            fs.echo("base", "base.txt", false);
            repository.addFileToStaging("base.txt", fs.cat("base.txt"));
            int baseCommit = repository.createCommit("base", user);

            repository.createBranch("feature");
            repository.checkoutBranch("feature", fs);

            fs.touch("feature.txt");
            fs.echo("feature content", "feature.txt", false);
            repository.addFileToStaging("feature.txt", fs.cat("feature.txt"));
            int featureCommit = repository.createCommit("feature work", user);

            repository.checkoutBranch("main", fs);

            fs.touch("main.txt");
            fs.echo("main content", "main.txt", false);
            repository.addFileToStaging("main.txt", fs.cat("main.txt"));
            int mainCommit = repository.createCommit("main work", user);

            fs.touch("untracked.txt");
            fs.echo("keep me", "untracked.txt", false);

            std::vector<std::string> conflicts;
            std::vector<std::string> modifyDelete;
            MergeResult result = repository.mergeBranch(
                "feature", fs, user, conflicts, modifyDelete
            );

            require(result == MergeResult::MERGED,
                    "Clean three-way merge did not complete.");
            require(!repository.isMergeInProgress(),
                    "Merge state was not cleared after auto-commit.");
            require(fs.fileExistsByAbsolutePath("/clean-merge/feature.txt") &&
                    fs.fileExistsByAbsolutePath("/clean-merge/main.txt"),
                    "Clean merge did not apply both branches' files.");
            require(fs.fileExistsByAbsolutePath("/clean-merge/untracked.txt"),
                    "Unrelated untracked file was not preserved.");

            const Commit& mergeCommit =
                repository.getCommitHistory().at(repository.getHeadCommitId());
            require(mergeCommit.getParentIds().size() == 2,
                    "Merge commit does not have two parents.");
            require(mergeCommit.getParentIds()[0] == mainCommit &&
                    mergeCommit.getParentIds()[1] == featureCommit,
                    "Merge commit parents are incorrect.");
            require(repository.getHeadCommitId() != baseCommit,
                    "Merge commit was not created.");
        }

        // Content conflict remains unstaged until explicitly resolved.
        {
            FileSystem fs;
            fs.mkdir("content-conflict");
            fs.cd("content-conflict");
            Repository repository(fs.pwd());

            fs.touch("shared.txt");
            fs.echo("base", "shared.txt", false);
            repository.addFileToStaging("shared.txt", fs.cat("shared.txt"));
            repository.createCommit("base", user);

            repository.createBranch("feature");
            repository.checkoutBranch("feature", fs);
            fs.echo("feature version", "shared.txt", false);
            repository.addFileToStaging("shared.txt", fs.cat("shared.txt"));
            int featureCommit = repository.createCommit("feature edit", user);

            repository.checkoutBranch("main", fs);
            fs.echo("main version", "shared.txt", false);
            repository.addFileToStaging("shared.txt", fs.cat("shared.txt"));
            int mainCommit = repository.createCommit("main edit", user);

            std::vector<std::string> conflicts;
            std::vector<std::string> modifyDelete;
            MergeResult result = repository.mergeBranch(
                "feature", fs, user, conflicts, modifyDelete
            );

            require(result == MergeResult::CONFLICTS,
                    "Content conflict was not reported.");
            require(repository.isMergeInProgress(),
                    "Merge state was not retained for conflict resolution.");
            require(repository.getUnresolvedConflicts().count("shared.txt") == 1,
                    "Content conflict was not recorded as unresolved.");

            FileContent working = fs.cat("shared.txt");
            require(working.size() >= 5 &&
                    working[0] == "<<<<<<< HEAD" &&
                    working[2] == "=======" &&
                    working[4] == ">>>>>>> feature",
                    "Conflict markers were not written to the working file.");

            require(repository.getStagingArea().at("shared.txt")[0] ==
                        "main version",
                    "Conflicted file was incorrectly staged.");

            bool commitBlocked = false;
            try {
                repository.createCommit("should fail", user);
            } catch (const std::runtime_error&) {
                commitBlocked = true;
            }
            require(commitBlocked,
                    "Commit was allowed while conflicts remained.");

            FileContent resolved = oneLine("resolved version");
            fs.writeFileByAbsolutePath("/content-conflict/shared.txt", resolved);
            repository.addFileToStaging("shared.txt", resolved);
            require(repository.getUnresolvedConflicts().empty(),
                    "Adding the resolved file did not clear the conflict.");

            int mergeId = repository.createCommit("resolve merge", user);
            const Commit& mergeCommit =
                repository.getCommitHistory().at(mergeId);
            require(mergeCommit.getParentIds().size() == 2 &&
                    mergeCommit.getParentIds()[0] == mainCommit &&
                    mergeCommit.getParentIds()[1] == featureCommit,
                    "Resolved merge commit does not have two correct parents.");
        }

        // Modify/delete conflict where HEAD deleted the file; staging its deletion resolves it.
        {
            FileSystem fs;
            fs.mkdir("modify-delete");
            fs.cd("modify-delete");
            Repository repository(fs.pwd());

            fs.touch("document.txt");
            fs.echo("base", "document.txt", false);
            repository.addFileToStaging("document.txt", fs.cat("document.txt"));
            repository.createCommit("base", user);

            repository.createBranch("feature");
            repository.checkoutBranch("feature", fs);
            fs.echo("modified on feature", "document.txt", false);
            repository.addFileToStaging("document.txt", fs.cat("document.txt"));
            int featureCommit = repository.createCommit("modify file", user);

            repository.checkoutBranch("main", fs);
            fs.rm("document.txt");
            repository.stageFileDeletion("document.txt");
            int mainCommit = repository.createCommit("delete file", user);

            std::vector<std::string> conflicts;
            std::vector<std::string> modifyDelete;
            MergeResult result = repository.mergeBranch(
                "feature", fs, user, conflicts, modifyDelete
            );

            require(result == MergeResult::CONFLICTS,
                    "Modify/delete conflict was not reported.");
            require(modifyDelete.size() == 1 &&
                    modifyDelete[0] == "document.txt",
                    "Modify/delete conflict was not classified separately.");
            require(fs.fileExistsByAbsolutePath("/modify-delete/document.txt") &&
                    fs.cat("document.txt")[0] == "modified on feature",
                    "Modified version was not left in the working directory.");
            require(repository.getStagingArea().find("document.txt") ==
                        repository.getStagingArea().end(),
                    "Modify/delete conflict was incorrectly staged.");

            fs.rm("document.txt");
            repository.stageFileDeletion("document.txt");
            require(repository.getUnresolvedConflicts().empty(),
                    "Staging deletion did not resolve modify/delete conflict.");

            int mergeId = repository.createCommit("resolve deletion", user);
            const Commit& mergeCommit =
                repository.getCommitHistory().at(mergeId);
            require(mergeCommit.getParentIds().size() == 2 &&
                    mergeCommit.getParentIds()[0] == mainCommit &&
                    mergeCommit.getParentIds()[1] == featureCommit,
                    "Modify/delete resolution did not create a two-parent commit.");
        }

        // A three-way merge can replace a tracked directory tree with a file.
        {
            FileSystem fs;
            fs.mkdir("merge-path-transition");
            fs.cd("merge-path-transition");
            Repository repository(fs.pwd());

            fs.mkdir("docs");
            fs.cd("docs");
            fs.touch("guide.txt");
            fs.echo("guide", "guide.txt", false);
            repository.addFileToStaging("docs/guide.txt", fs.cat("guide.txt"));
            repository.createCommit("base directory", user);
            fs.cd("..");

            repository.createBranch("feature");
            repository.checkoutBranch("feature", fs);

            fs.cd("docs");
            fs.rm("guide.txt");
            fs.cd("..");
            fs.removeEmptyDirectoryByAbsolutePath(
                "/merge-path-transition/docs"
            );
            repository.stageFileDeletion("docs/guide.txt");
            fs.touch("docs");
            fs.echo("replacement file", "docs", false);
            repository.addFileToStaging("docs", fs.cat("docs"));
            int featureCommit = repository.createCommit(
                "replace directory with file",
                user
            );

            repository.checkoutBranch("main", fs);
            fs.touch("main.txt");
            fs.echo("main change", "main.txt", false);
            repository.addFileToStaging("main.txt", fs.cat("main.txt"));
            repository.createCommit("independent main change", user);

            std::vector<std::string> conflicts;
            std::vector<std::string> modifyDelete;
            MergeResult result = repository.mergeBranch(
                "feature", fs, user, conflicts, modifyDelete
            );

            require(result == MergeResult::MERGED,
                    "Directory-to-file merge did not complete.");
            require(fs.fileExistsByAbsolutePath(
                        "/merge-path-transition/docs"),
                    "Merged file was not created at the former directory path.");
            require(fs.cat("docs")[0] == "replacement file",
                    "Merged replacement file has incorrect content.");
            require(!fs.fileExistsByAbsolutePath(
                        "/merge-path-transition/docs/guide.txt"),
                    "Tracked child file remained after directory-to-file merge.");
            require(fs.fileExistsByAbsolutePath(
                        "/merge-path-transition/main.txt"),
                    "Independent main-branch change was lost.");
            require(repository.getHeadCommitId() != featureCommit,
                    "Three-way merge did not create a merge commit.");
        }

        std::cout << "All Repository merge execution tests passed."
                  << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
