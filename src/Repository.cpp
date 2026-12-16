
#include "Repository.h"
#include "FileSystem.h"

#include <ctime>
#include <stdexcept>
#include <vector>
#include <set>

namespace {

std::string normalizeRepositoryRoot(const std::string& rootPath) {
    if (rootPath.empty() || rootPath[0] != '/') {
        throw std::invalid_argument(
            "Repository root path must be absolute."
        );
    }

    std::string normalizedRoot = rootPath;

    while (normalizedRoot.size() > 1 &&
           normalizedRoot[normalizedRoot.size() - 1] == '/') {
        normalizedRoot.erase(normalizedRoot.size() - 1);
    }

    return normalizedRoot;
}

std::string toRelativePath(
    const std::string& absolutePath,
    const std::string& repositoryRoot
) {
    if (repositoryRoot == "/") {
        if (absolutePath.size() <= 1 ||
            absolutePath[0] != '/') {
            throw std::runtime_error(
                "File path is outside the repository."
            );
        }

        return absolutePath.substr(1);
    }

    if (absolutePath.size() <= repositoryRoot.size() ||
        absolutePath.compare(
            0,
            repositoryRoot.size(),
            repositoryRoot
        ) != 0 ||
        absolutePath[repositoryRoot.size()] != '/') {

        throw std::runtime_error(
            "File path is outside the repository."
        );
    }

    return absolutePath.substr(repositoryRoot.size() + 1);
}

std::string toAbsolutePath(
    const std::string& relativePath,
    const std::string& repositoryRoot
) {
    if (relativePath.empty() || relativePath[0] == '/') {
        throw std::runtime_error(
            "Invalid relative file path."
        );
    }

    if (repositoryRoot == "/") {
        return "/" + relativePath;
    }

    return repositoryRoot + "/" + relativePath;
}

FileSnapshot convertToRelativeSnapshot(
    const FileSnapshot& absoluteSnapshot,
    const std::string& repositoryRoot
) {
    FileSnapshot relativeSnapshot;

    for (FileSnapshot::const_iterator it = absoluteSnapshot.begin();
         it != absoluteSnapshot.end(); ++it) {

        std::string relativePath =
            toRelativePath(it->first, repositoryRoot);

        relativeSnapshot.insert(
            std::make_pair(relativePath, it->second)
        );
    }

    return relativeSnapshot;
}


FileContent mergeFileContents(
    const FileContent& baseContent,
    const FileContent& currentContent,
    const FileContent& targetContent,
    const std::string& targetBranchName,
    bool& hasConflict
) {
    if (currentContent == targetContent) {
        return currentContent;
    }

    if (currentContent == baseContent) {
        return targetContent;
    }

    if (targetContent == baseContent) {
        return currentContent;
    }

    FileContent mergedContent;
    std::size_t lineCount = baseContent.size();

    if (currentContent.size() > lineCount) {
        lineCount = currentContent.size();
    }
    if (targetContent.size() > lineCount) {
        lineCount = targetContent.size();
    }

    for (std::size_t i = 0; i < lineCount; ++i) {
        bool hasBaseLine = i < baseContent.size();
        bool hasCurrentLine = i < currentContent.size();
        bool hasTargetLine = i < targetContent.size();

        std::string baseLine = hasBaseLine ? baseContent[i] : "";
        std::string currentLine =
            hasCurrentLine ? currentContent[i] : "";
        std::string targetLine =
            hasTargetLine ? targetContent[i] : "";

        if (hasCurrentLine == hasTargetLine &&
            (!hasCurrentLine || currentLine == targetLine)) {
            if (hasCurrentLine) {
                mergedContent.push_back(currentLine);
            }
        } else if (hasCurrentLine == hasBaseLine &&
                   (!hasCurrentLine || currentLine == baseLine)) {
            if (hasTargetLine) {
                mergedContent.push_back(targetLine);
            }
        } else if (hasTargetLine == hasBaseLine &&
                   (!hasTargetLine || targetLine == baseLine)) {
            if (hasCurrentLine) {
                mergedContent.push_back(currentLine);
            }
        } else {
            hasConflict = true;
            mergedContent.push_back("<<<<<<< HEAD");

            if (hasCurrentLine) {
                mergedContent.push_back(currentLine);
            }

            mergedContent.push_back("=======");

            if (hasTargetLine) {
                mergedContent.push_back(targetLine);
            }

            mergedContent.push_back(">>>>>>> " + targetBranchName);
        }
    }

    return mergedContent;
}

}

Repository::Repository(const std::string& rootPath)
    : rootPath(normalizeRepositoryRoot(rootPath)),
      stagingArea(),
      commitHistory(),
      branches(),
      headBranchName("main"),
      headCommitId(-1),
      detachedHead(false),
      nextCommitId(1),
      mergeInProgress(false),
      mergeTargetCommitId(-1),
      unresolvedConflicts() {

    branches.insert(
        std::make_pair("main", Branch("main", -1))
    );
}

const std::string& Repository::getRootPath() const {
    return rootPath;
}

FileSnapshot& Repository::getStagingArea() {
    return stagingArea;
}

const FileSnapshot& Repository::getStagingArea() const {
    return stagingArea;
}

const std::map<int, Commit>& Repository::getCommitHistory() const {
    return commitHistory;
}

const std::map<std::string, Branch>& Repository::getBranches() const {
    return branches;
}

const std::string& Repository::getHeadBranchName() const {
    return headBranchName;
}

int Repository::getHeadCommitId() const {
    return headCommitId;
}

bool Repository::isDetachedHead() const {
    return detachedHead;
}

bool Repository::isMergeInProgress() const {
    return mergeInProgress;
}

int Repository::getMergeTargetCommitId() const {
    return mergeTargetCommitId;
}

const std::set<std::string>& Repository::getUnresolvedConflicts() const {
    return unresolvedConflicts;
}

void Repository::beginMerge(
    int targetCommitId,
    const std::vector<std::string>& conflictedFiles
) {
    if (detachedHead) {
        throw std::runtime_error(
            "Cannot merge while in detached HEAD state."
        );
    }

    if (mergeInProgress) {
        throw std::runtime_error(
            "A merge is already in progress."
        );
    }

    if (headCommitId == -1 || !hasCommit(headCommitId)) {
        throw std::runtime_error(
            "Cannot merge before the first commit."
        );
    }

    if (!hasCommit(targetCommitId)) {
        throw std::runtime_error(
            "Merge target commit does not exist."
        );
    }

    if (targetCommitId == headCommitId) {
        throw std::invalid_argument(
            "Merge target must differ from HEAD."
        );
    }

    std::set<std::string> conflicts;

    for (std::size_t i = 0; i < conflictedFiles.size(); ++i) {
        if (conflictedFiles[i].empty()) {
            throw std::invalid_argument(
                "Conflict file path cannot be empty."
            );
        }

        conflicts.insert(conflictedFiles[i]);
    }

    mergeTargetCommitId = targetCommitId;
    unresolvedConflicts = conflicts;
    mergeInProgress = true;
}

int Repository::getNextCommitId() const {
    return nextCommitId;
}

bool Repository::hasBranch(const std::string& branchName) const {
    return branches.find(branchName) != branches.end();
}

bool Repository::hasCommit(int commitId) const {
    return commitHistory.find(commitId) != commitHistory.end();
}

bool Repository::isAncestorCommit(
    int ancestorId,
    int descendantId
) const {
    if (!hasCommit(ancestorId) || !hasCommit(descendantId)) {
        return false;
    }

    std::vector<int> pending;
    std::set<int> visited;

    pending.push_back(descendantId);

    while (!pending.empty()) {
        int currentId = pending.back();
        pending.pop_back();

        if (currentId == ancestorId) {
            return true;
        }

        if (visited.find(currentId) != visited.end()) {
            continue;
        }

        visited.insert(currentId);

        const std::vector<int>& parents =
            commitHistory.at(currentId).getParentIds();

        for (std::size_t i = 0; i < parents.size(); ++i) {
            if (hasCommit(parents[i])) {
                pending.push_back(parents[i]);
            }
        }
    }

    return false;
}

bool Repository::isValidBranchName(
    const std::string& branchName
) const {
    if (branchName.empty()) {
        return false;
    }

    bool containsNonDigit = false;

    for (std::size_t i = 0; i < branchName.size(); ++i) {
        char character = branchName[i];

        bool isLetter =
            (character >= 'a' && character <= 'z') ||
            (character >= 'A' && character <= 'Z');

        bool isDigit =
            character >= '0' && character <= '9';

        bool isAllowedSymbol =
            character == '-' ||
            character == '.' ||
            character == '_';

        if (!isLetter && !isDigit && !isAllowedSymbol) {
            return false;
        }

        if (!isDigit) {
            containsNonDigit = true;
        }
    }

    return containsNonDigit;
}

int Repository::createCommit(
    const std::string& message,
    const UserConfig& userConfig
) {
    if (detachedHead) {
        throw std::runtime_error(
            "Cannot commit while in detached HEAD state."
        );
    }

    if (!userConfig.isConfigured()) {
        throw std::runtime_error(
            "User name and email must be configured before committing."
        );
    }

    if (mergeInProgress && !unresolvedConflicts.empty()) {
        throw std::runtime_error(
            "Cannot complete merge: unresolved conflicts remain."
        );
    }

    if (headCommitId != -1 && !hasCommit(headCommitId)) {
        throw std::runtime_error(
            "HEAD points to an invalid commit."
        );
    }

    FileSnapshot previousSnapshot;
    std::vector<int> parentIds;

    if (headCommitId != -1) {
        previousSnapshot = commitHistory.at(headCommitId).getSnapshot();
        parentIds.push_back(headCommitId);
    }

    if (mergeInProgress) {
        if (!hasCommit(mergeTargetCommitId)) {
            throw std::runtime_error(
                "Merge target commit no longer exists."
            );
        }

        parentIds.push_back(mergeTargetCommitId);
    }

    if (!mergeInProgress && stagingArea == previousSnapshot) {
        throw std::runtime_error(
            "No changes added to commit."
        );
    }

    int newCommitId = nextCommitId;

    Commit newCommit(
        newCommitId,
        parentIds,
        message,
        userConfig.getUserName(),
        userConfig.getUserEmail(),
        std::time(0),
        stagingArea
    );

    commitHistory.insert(
        std::make_pair(newCommitId, newCommit)
    );

    headCommitId = newCommitId;

    branches.at(headBranchName).setCommitId(newCommitId);

    ++nextCommitId;

    if (mergeInProgress) {
        mergeInProgress = false;
        mergeTargetCommitId = -1;
        unresolvedConflicts.clear();
    }

    return newCommitId;
}

void Repository::addFileToStaging(
    const std::string& filePath,
    const FileContent& content
) {
    if (filePath.empty()) {
        throw std::invalid_argument(
            "File path cannot be empty."
        );
    }

    stagingArea[filePath] = content;

    if (mergeInProgress) {
        unresolvedConflicts.erase(filePath);
    }
}

void Repository::stageFileDeletion(const std::string& filePath) {
    if (filePath.empty()) {
        throw std::invalid_argument(
            "File path cannot be empty."
        );
    }

    bool existsInStaging =
        stagingArea.find(filePath) != stagingArea.end();

    bool existsInLastCommit = false;

    if (headCommitId != -1) {
        const FileSnapshot& lastSnapshot =
            commitHistory.at(headCommitId).getSnapshot();

        existsInLastCommit =
            lastSnapshot.find(filePath) != lastSnapshot.end();
    }

    bool isUnresolvedConflict =
        mergeInProgress &&
        unresolvedConflicts.find(filePath) != unresolvedConflicts.end();

    if (!existsInStaging &&
        !existsInLastCommit &&
        !isUnresolvedConflict) {
        throw std::runtime_error(
            "File is not tracked by the repository."
        );
    }

    stagingArea.erase(filePath);

    if (mergeInProgress) {
        unresolvedConflicts.erase(filePath);
    }
}

void Repository::resetStagedFile(const std::string& filePath) {
    if (filePath.empty()) {
        throw std::invalid_argument(
            "File path cannot be empty."
        );
    }

    if (headCommitId == -1) {
        stagingArea.erase(filePath);
        return;
    }

    const FileSnapshot& lastSnapshot =
        commitHistory.at(headCommitId).getSnapshot();

    FileSnapshot::const_iterator fileIterator =
        lastSnapshot.find(filePath);

    if (fileIterator != lastSnapshot.end()) {
        stagingArea[filePath] = fileIterator->second;
    } else {
        stagingArea.erase(filePath);
    }
}

void Repository::createBranch(const std::string& branchName) {
    if (headCommitId == -1) {
        throw std::runtime_error(
            "Cannot create a branch before the first commit."
        );
    }

    if (!isValidBranchName(branchName)) {
        throw std::invalid_argument(
            "Invalid branch name."
        );
    }

    if (hasBranch(branchName)) {
        throw std::runtime_error(
            "Branch already exists."
        );
    }

    branches.insert(
        std::make_pair(
            branchName,
            Branch(branchName, headCommitId)
        )
    );
}

void Repository::deleteBranch(const std::string& branchName) {
    if (!hasBranch(branchName)) {
        throw std::runtime_error(
            "Branch does not exist."
        );
    }

    if (!detachedHead && branchName == headBranchName) {
        throw std::runtime_error(
            "Cannot delete the currently active branch."
        );
    }

    branches.erase(branchName);
}

void Repository::checkoutSnapshot(
    const FileSnapshot& targetSnapshot,
    FileSystem& fileSystem
) {
    // Collect the current file snapshot.
    FileSnapshot absoluteCurrentSnapshot =
        fileSystem.snapshotFiles(rootPath);

    FileSnapshot currentSnapshot =
        convertToRelativeSnapshot(
            absoluteCurrentSnapshot,
            rootPath
        );

    // Collect all directories, including empty directories.
    std::vector<std::string> absoluteDirectories =
        fileSystem.snapshotDirectories(rootPath);

    std::vector<std::string> relativeDirectories;

    for (std::size_t i = 0; i < absoluteDirectories.size(); ++i) {
        relativeDirectories.push_back(
            toRelativePath(absoluteDirectories[i], rootPath)
        );
    }

    FileSnapshot previousSnapshot;

    if (headCommitId != -1) {
        if (!hasCommit(headCommitId)) {
            throw std::runtime_error(
                "HEAD points to an invalid commit."
            );
        }

        previousSnapshot =
            commitHistory.at(headCommitId).getSnapshot();
    }

    if (stagingArea != previousSnapshot) {
        throw std::runtime_error(
            "Checkout blocked: staged changes exist."
        );
    }

    // Reject modified or deleted tracked files.
    for (FileSnapshot::const_iterator it = stagingArea.begin();
         it != stagingArea.end(); ++it) {

        FileSnapshot::const_iterator currentFile =
            currentSnapshot.find(it->first);

        if (currentFile == currentSnapshot.end() ||
            currentFile->second != it->second) {

            throw std::runtime_error(
                "Checkout blocked: modified tracked files exist."
            );
        }
    }

    // Collect untracked files.
    std::vector<std::string> untrackedFiles;

    for (FileSnapshot::const_iterator it = currentSnapshot.begin();
         it != currentSnapshot.end(); ++it) {

        if (stagingArea.find(it->first) == stagingArea.end()) {
            untrackedFiles.push_back(it->first);
        }
    }

    // Check whether untracked files conflict with target files.
    for (std::size_t i = 0; i < untrackedFiles.size(); ++i) {
        for (FileSnapshot::const_iterator target =
                 targetSnapshot.begin();
             target != targetSnapshot.end(); ++target) {

            const std::string& untrackedPath = untrackedFiles[i];
            const std::string& targetPath = target->first;

            bool exactMatch = untrackedPath == targetPath;

            bool untrackedBlocksTarget =
                targetPath.size() > untrackedPath.size() &&
                targetPath.compare(
                    0,
                    untrackedPath.size(),
                    untrackedPath
                ) == 0 &&
                targetPath[untrackedPath.size()] == '/';

            bool targetBlocksUntracked =
                untrackedPath.size() > targetPath.size() &&
                untrackedPath.compare(
                    0,
                    targetPath.size(),
                    targetPath
                ) == 0 &&
                untrackedPath[targetPath.size()] == '/';

            if (exactMatch ||
                untrackedBlocksTarget ||
                targetBlocksUntracked) {

                throw std::runtime_error(
                    "Checkout blocked: untracked file would be overwritten: " +
                    untrackedPath
                );
            }
        }
    }

    // Find existing directories that conflict with target file paths.
    // They can only be removed if they contain tracked descendants.
    std::vector<std::string> directoriesToRemove;

    for (std::size_t i = 0; i < relativeDirectories.size(); ++i) {
        const std::string& directoryPath = relativeDirectories[i];

        bool blockedByTargetFile = false;

        for (FileSnapshot::const_iterator target =
                 targetSnapshot.begin();
             target != targetSnapshot.end(); ++target) {

            const std::string& targetPath = target->first;

            bool targetIsDirectoryPath =
                targetPath == directoryPath;

            bool targetIsAncestorOfDirectory =
                directoryPath.size() > targetPath.size() &&
                directoryPath.compare(
                    0,
                    targetPath.size(),
                    targetPath
                ) == 0 &&
                directoryPath[targetPath.size()] == '/';

            if (targetIsDirectoryPath ||
                targetIsAncestorOfDirectory) {
                blockedByTargetFile = true;
                break;
            }
        }

        if (!blockedByTargetFile) {
            continue;
        }

        // Empty or untracked directories must never be removed.
        bool hasTrackedDescendant = false;
        const std::string directoryPrefix = directoryPath + "/";

        for (FileSnapshot::const_iterator tracked =
                 stagingArea.begin();
             tracked != stagingArea.end(); ++tracked) {

            if (tracked->first.size() >= directoryPrefix.size() &&
                tracked->first.compare(
                    0,
                    directoryPrefix.size(),
                    directoryPrefix
                ) == 0) {

                hasTrackedDescendant = true;
                break;
            }
        }

        if (!hasTrackedDescendant) {
            throw std::runtime_error(
                "Checkout blocked: untracked directory would be overwritten: " +
                directoryPath
            );
        }

        const std::string absoluteDirectoryPath =
            toAbsolutePath(directoryPath, rootPath);

        // Do not remove a directory containing the current working directory.
        if (fileSystem.currentDirectoryIsWithinAbsolutePath(
                absoluteDirectoryPath)) {

            throw std::runtime_error(
                "Checkout blocked: current directory would be removed: " +
                directoryPath
            );
        }

        directoriesToRemove.push_back(absoluteDirectoryPath);
    }

    // Remove tracked files that do not exist in the target snapshot.
    for (FileSnapshot::const_iterator it = stagingArea.begin();
         it != stagingArea.end(); ++it) {

        if (targetSnapshot.find(it->first) == targetSnapshot.end()) {
            fileSystem.removeFileByAbsolutePath(
                toAbsolutePath(it->first, rootPath)
            );
        }
    }

    // Sort directories from deepest to shallowest.
    for (std::size_t i = 0; i < directoriesToRemove.size(); ++i) {
        for (std::size_t j = i + 1;
             j < directoriesToRemove.size(); ++j) {

            if (directoriesToRemove[j].size() >
                directoriesToRemove[i].size()) {

                std::string temporary = directoriesToRemove[i];
                directoriesToRemove[i] = directoriesToRemove[j];
                directoriesToRemove[j] = temporary;
            }
        }
    }

    // Remove only empty directories.
    for (std::size_t i = 0; i < directoriesToRemove.size(); ++i) {
        fileSystem.removeEmptyDirectoryByAbsolutePath(
            directoriesToRemove[i]
        );
    }

    // Write target files after conflicting directories are removed.
    for (FileSnapshot::const_iterator it = targetSnapshot.begin();
         it != targetSnapshot.end(); ++it) {

        fileSystem.writeFileByAbsolutePath(
            toAbsolutePath(it->first, rootPath),
            it->second
        );
    }

    // Update staging only after the workspace has been updated successfully.
    stagingArea = targetSnapshot;
}

void Repository::applyMergeSnapshot(
    const FileSnapshot& mergeSnapshot,
    const std::vector<std::string>& conflictedFiles,
    FileSystem& fileSystem
) {
    if (headCommitId == -1 || !hasCommit(headCommitId)) {
        throw std::runtime_error(
            "Cannot apply a merge without a valid HEAD commit."
        );
    }

    const FileSnapshot& headSnapshot =
        commitHistory.at(headCommitId).getSnapshot();

    if (stagingArea != headSnapshot) {
        throw std::runtime_error(
            "Merge blocked: staged changes exist."
        );
    }

    FileSnapshot currentSnapshot = convertToRelativeSnapshot(
        fileSystem.snapshotFiles(rootPath),
        rootPath
    );

    for (FileSnapshot::const_iterator it = headSnapshot.begin();
         it != headSnapshot.end(); ++it) {
        FileSnapshot::const_iterator currentFile =
            currentSnapshot.find(it->first);

        if (currentFile == currentSnapshot.end() ||
            currentFile->second != it->second) {
            throw std::runtime_error(
                "Merge blocked: tracked working files have local changes."
            );
        }
    }

    // Untracked files must not be overwritten by the merge result.
    for (FileSnapshot::const_iterator current = currentSnapshot.begin();
         current != currentSnapshot.end(); ++current) {
        if (headSnapshot.find(current->first) != headSnapshot.end()) {
            continue;
        }

        for (FileSnapshot::const_iterator target = mergeSnapshot.begin();
             target != mergeSnapshot.end(); ++target) {
            const std::string& untrackedPath = current->first;
            const std::string& targetPath = target->first;

            bool exactMatch = untrackedPath == targetPath;
            bool untrackedBlocksTarget =
                targetPath.size() > untrackedPath.size() &&
                targetPath.compare(0, untrackedPath.size(), untrackedPath) == 0 &&
                targetPath[untrackedPath.size()] == '/';
            bool targetBlocksUntracked =
                untrackedPath.size() > targetPath.size() &&
                untrackedPath.compare(0, targetPath.size(), targetPath) == 0 &&
                untrackedPath[targetPath.size()] == '/';

            if (exactMatch || untrackedBlocksTarget || targetBlocksUntracked) {
                throw std::runtime_error(
                    "Merge blocked: untracked file would be overwritten: " +
                    untrackedPath
                );
            }
        }
    }

    // Preflight directory/file path transitions before changing the workspace.
    std::vector<std::string> directoriesToRemove;
    std::vector<std::string> absoluteDirectories =
        fileSystem.snapshotDirectories(rootPath);

    for (std::size_t i = 0; i < absoluteDirectories.size(); ++i) {
        const std::string directoryPath =
            toRelativePath(absoluteDirectories[i], rootPath);
        const std::string directoryPrefix = directoryPath + "/";
        bool blockedByTargetFile = false;

        for (FileSnapshot::const_iterator target = mergeSnapshot.begin();
             target != mergeSnapshot.end(); ++target) {
            const std::string& targetPath = target->first;

            // A target file at this directory path, or above it,
            // requires the existing directory tree to be removed.
            if (targetPath == directoryPath ||
                (directoryPath.size() > targetPath.size() &&
                 directoryPath.compare(
                     0,
                     targetPath.size(),
                     targetPath
                 ) == 0 &&
                 directoryPath[targetPath.size()] == '/')) {
                blockedByTargetFile = true;
                break;
            }
        }

        if (!blockedByTargetFile) {
            continue;
        }

        bool hasTrackedDescendant = false;
        for (FileSnapshot::const_iterator tracked = headSnapshot.begin();
             tracked != headSnapshot.end(); ++tracked) {
            if (tracked->first.size() > directoryPath.size() &&
                tracked->first.compare(
                    0,
                    directoryPrefix.size(),
                    directoryPrefix
                ) == 0) {
                hasTrackedDescendant = true;
                break;
            }
        }

        if (!hasTrackedDescendant) {
            throw std::runtime_error(
                "Merge blocked: untracked directory would be overwritten: " +
                directoryPath
            );
        }

        for (FileSnapshot::const_iterator current = currentSnapshot.begin();
             current != currentSnapshot.end(); ++current) {
            if (current->first.size() > directoryPath.size() &&
                current->first.compare(
                    0,
                    directoryPrefix.size(),
                    directoryPrefix
                ) == 0 &&
                headSnapshot.find(current->first) == headSnapshot.end()) {
                throw std::runtime_error(
                    "Merge blocked: untracked file would be overwritten: " +
                    current->first
                );
            }
        }

        const std::string absoluteDirectoryPath =
            toAbsolutePath(directoryPath, rootPath);

        if (fileSystem.currentDirectoryIsWithinAbsolutePath(
                absoluteDirectoryPath)) {
            throw std::runtime_error(
                "Merge blocked: current directory would be removed: " +
                directoryPath
            );
        }

        directoriesToRemove.push_back(absoluteDirectoryPath);
    }

    // Remove tracked files that are absent from the merge result.
    for (FileSnapshot::const_iterator it = headSnapshot.begin();
         it != headSnapshot.end(); ++it) {
        if (mergeSnapshot.find(it->first) == mergeSnapshot.end() &&
            fileSystem.fileExistsByAbsolutePath(
                toAbsolutePath(it->first, rootPath)
            )) {
            fileSystem.removeFileByAbsolutePath(
                toAbsolutePath(it->first, rootPath)
            );
        }
    }

    // Remove only empty directories, deepest first. Never recurse.
    for (std::size_t i = 0; i < directoriesToRemove.size(); ++i) {
        for (std::size_t j = i + 1;
             j < directoriesToRemove.size(); ++j) {
            if (directoriesToRemove[j].size() >
                directoriesToRemove[i].size()) {
                std::string temporary = directoriesToRemove[i];
                directoriesToRemove[i] = directoriesToRemove[j];
                directoriesToRemove[j] = temporary;
            }
        }
    }

    for (std::size_t i = 0; i < directoriesToRemove.size(); ++i) {
        fileSystem.removeEmptyDirectoryByAbsolutePath(
            directoriesToRemove[i]
        );
    }

    // Write merged files, including conflict markers where required.
    for (FileSnapshot::const_iterator it = mergeSnapshot.begin();
         it != mergeSnapshot.end(); ++it) {
        fileSystem.writeFileByAbsolutePath(
            toAbsolutePath(it->first, rootPath),
            it->second
        );
    }

    // Non-conflicting results are staged. Conflicting paths retain their
    // current-branch staging state until the user resolves them with add/rm.
    FileSnapshot mergedStaging = mergeSnapshot;

    for (std::size_t i = 0; i < conflictedFiles.size(); ++i) {
        const std::string& path = conflictedFiles[i];
        mergedStaging.erase(path);

        FileSnapshot::const_iterator currentVersion =
            headSnapshot.find(path);

        if (currentVersion != headSnapshot.end()) {
            mergedStaging[path] = currentVersion->second;
        }
    }

    stagingArea.swap(mergedStaging);
}

MergeResult Repository::mergeBranch(
    const std::string& branchName,
    FileSystem& fileSystem,
    const UserConfig& userConfig,
    std::vector<std::string>& conflictedFiles,
    std::vector<std::string>& modifyDeleteFiles
) {
    conflictedFiles.clear();
    modifyDeleteFiles.clear();

    if (detachedHead) {
        throw std::runtime_error(
            "Cannot merge while in detached HEAD state."
        );
    }

    if (mergeInProgress) {
        throw std::runtime_error(
            "A merge is already in progress."
        );
    }

    if (headCommitId == -1 || !hasCommit(headCommitId)) {
        throw std::runtime_error(
            "Cannot merge before the first commit."
        );
    }

    // All merge modes require a clean tracked index and working tree.
    const FileSnapshot& currentHeadSnapshot =
        commitHistory.at(headCommitId).getSnapshot();

    if (stagingArea != currentHeadSnapshot) {
        throw std::runtime_error(
            "Merge blocked: staged changes exist."
        );
    }

    FileSnapshot currentWorkingSnapshot = convertToRelativeSnapshot(
        fileSystem.snapshotFiles(rootPath),
        rootPath
    );

    for (FileSnapshot::const_iterator tracked = currentHeadSnapshot.begin();
         tracked != currentHeadSnapshot.end(); ++tracked) {
        FileSnapshot::const_iterator working =
            currentWorkingSnapshot.find(tracked->first);

        if (working == currentWorkingSnapshot.end() ||
            working->second != tracked->second) {
            throw std::runtime_error(
                "Merge blocked: tracked working files have local changes."
            );
        }
    }

    std::map<std::string, Branch>::const_iterator targetBranch =
        branches.find(branchName);

    if (targetBranch == branches.end()) {
        throw std::runtime_error("Merge branch does not exist.");
    }

    int targetCommitId = targetBranch->second.getCommitId();

    if (!hasCommit(targetCommitId)) {
        throw std::runtime_error(
            "Merge branch does not point to a valid commit."
        );
    }

    if (targetCommitId == headCommitId ||
        isAncestorCommit(targetCommitId, headCommitId)) {
        return MergeResult::ALREADY_UP_TO_DATE;
    }

    if (isAncestorCommit(headCommitId, targetCommitId)) {
        fastForwardCurrentBranch(targetCommitId, fileSystem);
        return MergeResult::FAST_FORWARD;
    }

    if (!userConfig.isConfigured()) {
        throw std::runtime_error(
            "User name and email must be configured before merging."
        );
    }

    int baseCommitId =
        findCommonAncestorCommit(headCommitId, targetCommitId);

    FileSnapshot mergeSnapshot = buildMergeSnapshot(
        baseCommitId,
        targetCommitId,
        branchName,
        conflictedFiles,
        modifyDeleteFiles
    );

    applyMergeSnapshot(mergeSnapshot, conflictedFiles, fileSystem);

    beginMerge(targetCommitId, conflictedFiles);

    if (conflictedFiles.empty()) {
        createCommit(
            "Merge branch '" + branchName + "' into " + headBranchName,
            userConfig
        );
        return MergeResult::MERGED;
    }

    return MergeResult::CONFLICTS;
}

void Repository::checkoutBranch(
    const std::string& branchName,
    FileSystem& fileSystem
) {
    if (mergeInProgress) {
        throw std::runtime_error(
            "Cannot checkout while a merge is in progress."
        );
    }

    std::map<std::string, Branch>::const_iterator branchIterator =
        branches.find(branchName);

    if (branchIterator == branches.end()) {
        throw std::runtime_error(
            "Branch does not exist."
        );
    }

    if (!detachedHead && headBranchName == branchName) {
        return;
    }

    int targetCommitId = branchIterator->second.getCommitId();

    FileSnapshot targetSnapshot;

    if (targetCommitId != -1) {
        if (!hasCommit(targetCommitId)) {
            throw std::runtime_error(
                "Branch points to an invalid commit."
            );
        }

        targetSnapshot =
            commitHistory.at(targetCommitId).getSnapshot();
    }

    checkoutSnapshot(targetSnapshot, fileSystem);

    headBranchName = branchName;
    headCommitId = targetCommitId;
    detachedHead = false;
}

void Repository::checkoutCommit(
    int commitId,
    FileSystem& fileSystem
) {
    if (mergeInProgress) {
        throw std::runtime_error(
            "Cannot checkout while a merge is in progress."
        );
    }

    if (!hasCommit(commitId)) {
        throw std::runtime_error(
            "Commit does not exist."
        );
    }

    const FileSnapshot& targetSnapshot =
        commitHistory.at(commitId).getSnapshot();

    checkoutSnapshot(targetSnapshot, fileSystem);

    headCommitId = commitId;
    detachedHead = true;
}

int Repository::findCommonAncestorCommit(
    int firstCommitId,
    int secondCommitId
) const {
    if (!hasCommit(firstCommitId) || !hasCommit(secondCommitId)) {
        throw std::invalid_argument(
            "Cannot find a common ancestor for an unknown commit."
        );
    }

    std::map<int, int> firstDistances;
    std::vector<int> pending;
    pending.push_back(firstCommitId);
    firstDistances[firstCommitId] = 0;

    for (std::size_t index = 0; index < pending.size(); ++index) {
        int currentId = pending[index];
        const std::vector<int>& parents =
            commitHistory.at(currentId).getParentIds();

        for (std::size_t i = 0; i < parents.size(); ++i) {
            if (!hasCommit(parents[i]) ||
                firstDistances.find(parents[i]) != firstDistances.end()) {
                continue;
            }

            firstDistances[parents[i]] =
                firstDistances[currentId] + 1;
            pending.push_back(parents[i]);
        }
    }

    std::map<int, int> secondDistances;
    pending.clear();
    pending.push_back(secondCommitId);
    secondDistances[secondCommitId] = 0;

    for (std::size_t index = 0; index < pending.size(); ++index) {
        int currentId = pending[index];
        const std::vector<int>& parents =
            commitHistory.at(currentId).getParentIds();

        for (std::size_t i = 0; i < parents.size(); ++i) {
            if (!hasCommit(parents[i]) ||
                secondDistances.find(parents[i]) != secondDistances.end()) {
                continue;
            }

            secondDistances[parents[i]] =
                secondDistances[currentId] + 1;
            pending.push_back(parents[i]);
        }
    }

    int bestAncestorId = -1;
    int bestDistance = 0;

    for (std::map<int, int>::const_iterator it = firstDistances.begin();
         it != firstDistances.end(); ++it) {
        std::map<int, int>::const_iterator other =
            secondDistances.find(it->first);

        if (other == secondDistances.end()) {
            continue;
        }

        int totalDistance = it->second + other->second;

        if (bestAncestorId == -1 ||
            totalDistance < bestDistance ||
            (totalDistance == bestDistance &&
             it->first > bestAncestorId)) {
            bestAncestorId = it->first;
            bestDistance = totalDistance;
        }
    }

    return bestAncestorId;
}

FileSnapshot Repository::buildMergeSnapshot(
    int baseCommitId,
    int targetCommitId,
    const std::string& targetBranchName,
    std::vector<std::string>& conflictedFiles,
    std::vector<std::string>& modifyDeleteFiles
) const {
    if (detachedHead) {
        throw std::runtime_error(
            "Cannot prepare a merge while in detached HEAD state."
        );
    }

    if (mergeInProgress) {
        throw std::runtime_error(
            "A merge is already in progress."
        );
    }

    if (headCommitId == -1 || !hasCommit(headCommitId)) {
        throw std::runtime_error(
            "Current HEAD does not point to a valid commit."
        );
    }

    if ((baseCommitId != -1 && !hasCommit(baseCommitId)) ||
        !hasCommit(targetCommitId)) {
        throw std::invalid_argument(
            "Merge snapshot references an unknown commit."
        );
    }

    if (targetCommitId == headCommitId) {
        throw std::invalid_argument(
            "Merge target must differ from HEAD."
        );
    }

    if (targetBranchName.empty()) {
        throw std::invalid_argument(
            "Target branch name cannot be empty."
        );
    }

    FileSnapshot emptyBaseSnapshot;
    const FileSnapshot& baseSnapshot = baseCommitId == -1 ?
        emptyBaseSnapshot : commitHistory.at(baseCommitId).getSnapshot();
    const FileSnapshot& currentSnapshot =
        commitHistory.at(headCommitId).getSnapshot();
    const FileSnapshot& targetSnapshot =
        commitHistory.at(targetCommitId).getSnapshot();

    std::set<std::string> allPaths;
    for (FileSnapshot::const_iterator it = baseSnapshot.begin();
         it != baseSnapshot.end(); ++it) {
        allPaths.insert(it->first);
    }
    for (FileSnapshot::const_iterator it = currentSnapshot.begin();
         it != currentSnapshot.end(); ++it) {
        allPaths.insert(it->first);
    }
    for (FileSnapshot::const_iterator it = targetSnapshot.begin();
         it != targetSnapshot.end(); ++it) {
        allPaths.insert(it->first);
    }

    FileSnapshot result;
    conflictedFiles.clear();
    modifyDeleteFiles.clear();

    for (std::set<std::string>::const_iterator path = allPaths.begin();
         path != allPaths.end(); ++path) {
        FileSnapshot::const_iterator baseIt = baseSnapshot.find(*path);
        FileSnapshot::const_iterator currentIt = currentSnapshot.find(*path);
        FileSnapshot::const_iterator targetIt = targetSnapshot.find(*path);

        bool inBase = baseIt != baseSnapshot.end();
        bool inCurrent = currentIt != currentSnapshot.end();
        bool inTarget = targetIt != targetSnapshot.end();

        FileContent emptyContent;
        const FileContent& baseContent =
            inBase ? baseIt->second : emptyContent;
        const FileContent& currentContent =
            inCurrent ? currentIt->second : emptyContent;
        const FileContent& targetContent =
            inTarget ? targetIt->second : emptyContent;

        if (currentContent == targetContent &&
            inCurrent == inTarget) {
            if (inCurrent) {
                result[*path] = currentContent;
            }
            continue;
        }

        if (currentContent == baseContent && inCurrent == inBase) {
            if (inTarget) {
                result[*path] = targetContent;
            }
            continue;
        }

        if (targetContent == baseContent && inTarget == inBase) {
            if (inCurrent) {
                result[*path] = currentContent;
            }
            continue;
        }

        if (!inCurrent || !inTarget) {
            const FileContent& changedContent =
                inCurrent ? currentContent : targetContent;

            result[*path] = changedContent;
            conflictedFiles.push_back(*path);
            modifyDeleteFiles.push_back(*path);
            continue;
        }

        // If both branches independently added the same path, different
        // file contents are a conflict even when one version only adds
        // trailing lines that do not overlap by line index.
        if (!inBase && inCurrent && inTarget &&
            currentContent != targetContent) {
            FileContent conflictContent;
            conflictContent.push_back("<<<<<<< HEAD");

            for (std::size_t i = 0; i < currentContent.size(); ++i) {
                conflictContent.push_back(currentContent[i]);
            }

            conflictContent.push_back("=======");

            for (std::size_t i = 0; i < targetContent.size(); ++i) {
                conflictContent.push_back(targetContent[i]);
            }

            conflictContent.push_back(">>>>>>> " + targetBranchName);
            result[*path] = conflictContent;
            conflictedFiles.push_back(*path);
            continue;
        }

        bool hasConflict = false;
        FileContent mergedContent = mergeFileContents(
            baseContent,
            currentContent,
            targetContent,
            targetBranchName,
            hasConflict
        );

        result[*path] = mergedContent;

        if (hasConflict) {
            conflictedFiles.push_back(*path);
        }
    }

    return result;
}

void Repository::fastForwardCurrentBranch(
    int targetCommitId,
    FileSystem& fileSystem
) {
    if (detachedHead) {
        throw std::runtime_error(
            "Cannot fast-forward while in detached HEAD state."
        );
    }

    if (mergeInProgress) {
        throw std::runtime_error(
            "Cannot fast-forward while a merge is in progress."
        );
    }

    if (headCommitId == -1 || !hasCommit(headCommitId)) {
        throw std::runtime_error(
            "Current HEAD does not point to a valid commit."
        );
    }

    if (!hasCommit(targetCommitId)) {
        throw std::runtime_error(
            "Fast-forward target commit does not exist."
        );
    }

    if (!isAncestorCommit(headCommitId, targetCommitId)) {
        throw std::runtime_error(
            "Fast-forward target is not a descendant of HEAD."
        );
    }

    if (targetCommitId == headCommitId) {
        return;
    }

    const FileSnapshot& targetSnapshot =
        commitHistory.at(targetCommitId).getSnapshot();

    checkoutSnapshot(targetSnapshot, fileSystem);

    headCommitId = targetCommitId;
    branches.at(headBranchName).setCommitId(targetCommitId);
}

std::vector<std::string> Repository::diffFile(
    const std::string& fileName,
    FileSystem& fileSystem
) const {
    if (fileName.empty() || fileName.find('/') != std::string::npos) {
        throw std::invalid_argument(
            "A file name in the current directory is required."
        );
    }

    std::string currentDirectory = fileSystem.pwd();

    std::string absoluteFilePath;

    if (currentDirectory == "/") {
        absoluteFilePath = "/" + fileName;
    } else {
        absoluteFilePath = currentDirectory + "/" + fileName;
    }

    std::string normalizedRoot = rootPath;

    while (normalizedRoot.size() > 1 &&
           normalizedRoot[normalizedRoot.size() - 1] == '/') {
        normalizedRoot.erase(normalizedRoot.size() - 1);
    }

    std::string relativeFilePath;

    if (normalizedRoot == "/") {
        if (absoluteFilePath.size() <= 1 ||
            absoluteFilePath[0] != '/') {
            throw std::runtime_error(
                "File is outside the repository."
            );
        }

        relativeFilePath = absoluteFilePath.substr(1);
    } else {
        if (absoluteFilePath.size() <= normalizedRoot.size() ||
            absoluteFilePath.compare(
                0,
                normalizedRoot.size(),
                normalizedRoot
            ) != 0 ||
            absoluteFilePath[normalizedRoot.size()] != '/') {

            throw std::runtime_error(
                "File is outside the repository."
            );
        }

        relativeFilePath =
            absoluteFilePath.substr(normalizedRoot.size() + 1);
    }

    if (!fileSystem.fileExistsByAbsolutePath(absoluteFilePath)) {
        throw std::runtime_error(
            "File does not exist in the working directory."
        );
    }

    FileSnapshot::const_iterator stagedFile =
        stagingArea.find(relativeFilePath);

    if (stagedFile == stagingArea.end()) {
        throw std::runtime_error(
            "Cannot diff an untracked file."
        );
    }

    FileContent currentContent =
        fileSystem.readFileByAbsolutePath(absoluteFilePath);

    const FileContent& stagedContent = stagedFile->second;

    std::vector<std::string> result;

    std::size_t maxLines = currentContent.size();

    if (stagedContent.size() > maxLines) {
        maxLines = stagedContent.size();
    }

    for (std::size_t i = 0; i < maxLines; ++i) {
        bool oldLineExists = i < stagedContent.size();
        bool newLineExists = i < currentContent.size();

        if (oldLineExists && newLineExists &&
            stagedContent[i] == currentContent[i]) {
            continue;
        }

        result.push_back(
            "Line " + std::to_string(i + 1) + ":"
        );

        if (oldLineExists) {
            result.push_back("- " + stagedContent[i]);
        }

        if (newLineExists) {
            result.push_back("+ " + currentContent[i]);
        }
    }

    return result;
}
