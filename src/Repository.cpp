
#include "Repository.h"
#include "FileSystem.h"

#include <ctime>
#include <stdexcept>
#include <vector>

Repository::Repository(const std::string& rootPath)
    : rootPath(rootPath),
      stagingArea(),
      commitHistory(),
      branches(),
      headBranchName("main"),
      headCommitId(-1),
      detachedHead(false),
      nextCommitId(1) {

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

int Repository::getNextCommitId() const {
    return nextCommitId;
}

bool Repository::hasBranch(const std::string& branchName) const {
    return branches.find(branchName) != branches.end();
}

bool Repository::hasCommit(int commitId) const {
    return commitHistory.find(commitId) != commitHistory.end();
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

    if (stagingArea == previousSnapshot) {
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

    if (!existsInStaging && !existsInLastCommit) {
        throw std::runtime_error(
            "File is not tracked by the repository."
        );
    }

    stagingArea.erase(filePath);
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
    FileSnapshot currentSnapshot =
        fileSystem.snapshotFiles(rootPath);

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

    std::vector<std::string> untrackedFiles;

    for (FileSnapshot::const_iterator it = currentSnapshot.begin();
         it != currentSnapshot.end(); ++it) {

        if (stagingArea.find(it->first) == stagingArea.end()) {
            untrackedFiles.push_back(it->first);
        }
    }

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

    for (FileSnapshot::const_iterator it = stagingArea.begin();
         it != stagingArea.end(); ++it) {

        if (targetSnapshot.find(it->first) == targetSnapshot.end()) {
            fileSystem.removeFileByAbsolutePath(it->first);
        }
    }

    for (FileSnapshot::const_iterator it = targetSnapshot.begin();
         it != targetSnapshot.end(); ++it) {

        fileSystem.writeFileByAbsolutePath(
            it->first,
            it->second
        );
    }

    stagingArea = targetSnapshot;
}

void Repository::checkoutBranch(
    const std::string& branchName,
    FileSystem& fileSystem
) {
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

    // Normalize repository root.
    std::string normalizedRoot = rootPath;

    while (normalizedRoot.size() > 1 &&
           normalizedRoot[normalizedRoot.size() - 1] == '/') {
        normalizedRoot.erase(normalizedRoot.size() - 1);
    }

    // Ensure the current file belongs to this repository.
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
