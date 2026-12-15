
#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include <map>
#include <vector>
#include <set>

#include "Types.h"
#include "Commit.h"
#include "Branch.h"
#include "UserConfig.h"

class FileSystem;

enum class MergeResult {
    ALREADY_UP_TO_DATE,
    FAST_FORWARD,
    MERGED,
    CONFLICTS
};

class Repository {
private:
    std::string rootPath;

    FileSnapshot stagingArea;

    std::map<int, Commit> commitHistory;
    std::map<std::string, Branch> branches;

    std::string headBranchName;
    int headCommitId;
    bool detachedHead;

    int nextCommitId;

    bool mergeInProgress;
    int mergeTargetCommitId;
    std::set<std::string> unresolvedConflicts;

    bool isValidBranchName(const std::string& branchName) const;
    bool isAncestorCommit(int ancestorId, int descendantId) const;

    void checkoutSnapshot(
        const FileSnapshot& targetSnapshot,
        FileSystem& fileSystem
    );

    void applyMergeSnapshot(
        const FileSnapshot& mergeSnapshot,
        const std::vector<std::string>& conflictedFiles,
        FileSystem& fileSystem
    );

public:
    explicit Repository(const std::string& rootPath);

    const std::string& getRootPath() const;

    FileSnapshot& getStagingArea();
    const FileSnapshot& getStagingArea() const;

    const std::map<int, Commit>& getCommitHistory() const;
    const std::map<std::string, Branch>& getBranches() const;

    const std::string& getHeadBranchName() const;
    int getHeadCommitId() const;

    bool isDetachedHead() const;

    bool isMergeInProgress() const;
    int getMergeTargetCommitId() const;
    const std::set<std::string>& getUnresolvedConflicts() const;

    void beginMerge(
        int targetCommitId,
        const std::vector<std::string>& conflictedFiles
    );

    int getNextCommitId() const;

    bool hasBranch(const std::string& branchName) const;
    bool hasCommit(int commitId) const;

    int createCommit(
        const std::string& message,
        const UserConfig& userConfig
    );

    void addFileToStaging(
        const std::string& filePath,
        const FileContent& content
    );

    void stageFileDeletion(const std::string& filePath);

    void resetStagedFile(const std::string& filePath);

    void createBranch(const std::string& branchName);
    void deleteBranch(const std::string& branchName);

    void checkoutBranch(
        const std::string& branchName,
        FileSystem& fileSystem
    );

    void checkoutCommit(
        int commitId,
        FileSystem& fileSystem
    );

    void fastForwardCurrentBranch(
        int targetCommitId,
        FileSystem& fileSystem
    );

    MergeResult mergeBranch(
        const std::string& branchName,
        FileSystem& fileSystem,
        const UserConfig& userConfig,
        std::vector<std::string>& conflictedFiles,
        std::vector<std::string>& modifyDeleteFiles
    );

    int findCommonAncestorCommit(
        int firstCommitId,
        int secondCommitId
    ) const;

    FileSnapshot buildMergeSnapshot(
        int baseCommitId,
        int targetCommitId,
        const std::string& targetBranchName,
        std::vector<std::string>& conflictedFiles,
        std::vector<std::string>& modifyDeleteFiles
    ) const;

    std::vector<std::string> diffFile(
        const std::string& fileName,
        FileSystem& fileSystem
    ) const;
};

#endif
