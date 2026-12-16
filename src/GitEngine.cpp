#include "GitEngine.h"

#include "FileSystem.h"
#include "Repository.h"
#include "UserConfig.h"

#include <algorithm>
#include <climits>
#include <sstream>
#include <stdexcept>
#include <ctime>
#include <set>

namespace {

std::string normalizeAbsolutePath(const std::string& path) {
    if (path.empty() || path[0] != '/') {
        throw std::invalid_argument("An absolute virtual path is required.");
    }

    std::vector<std::string> parts;
    std::stringstream stream(path);
    std::string part;

    while (std::getline(stream, part, '/')) {
        if (part.empty() || part == ".") {
            continue;
        }

        if (part == "..") {
            if (!parts.empty()) {
                parts.pop_back();
            }
            continue;
        }

        parts.push_back(part);
    }

    std::string result;

    for (std::size_t i = 0; i < parts.size(); ++i) {
        result += "/" + parts[i];
    }

    return result.empty() ? "/" : result;
}

bool snapshotContains(
    const FileSnapshot& snapshot,
    const std::string& path
) {
    return snapshot.find(path) != snapshot.end();
}

} // namespace

GitEngine::GitEngine(FileSystem& fileSystem, UserConfig& userConfig)
    : fileSystem(fileSystem),
      userConfig(userConfig),
      repository(NULL) {
}

GitEngine::~GitEngine() {
    delete repository;
}

void GitEngine::ensureRepository() const {
    if (repository == NULL) {
        throw std::runtime_error(
            "Repository not initialized. Run git init first."
        );
    }
}

std::string GitEngine::resolveAbsolutePath(const std::string& path) const {
    if (path.empty()) {
        throw std::invalid_argument("Path cannot be empty.");
    }

    if (path[0] == '/') {
        return normalizeAbsolutePath(path);
    }

    const std::string currentPath = fileSystem.pwd();
    const std::string combined = currentPath == "/" ?
        currentPath + path : currentPath + "/" + path;

    return normalizeAbsolutePath(combined);
}

std::string GitEngine::toRepositoryRelativePath(
    const std::string& absolutePath
) const {
    const std::string& rootPath = repository->getRootPath();

    if (rootPath == "/") {
        if (absolutePath.size() <= 1 || absolutePath[0] != '/') {
            throw std::runtime_error("Path is outside the repository.");
        }

        return absolutePath.substr(1);
    }

    if (absolutePath.size() <= rootPath.size() ||
        absolutePath.compare(0, rootPath.size(), rootPath) != 0 ||
        absolutePath[rootPath.size()] != '/') {
        throw std::runtime_error("Path is outside the repository.");
    }

    return absolutePath.substr(rootPath.size() + 1);
}

bool GitEngine::isPathInsideDirectory(
    const std::string& filePath,
    const std::string& directoryPath
) const {
    if (directoryPath == "/") {
        return !filePath.empty() && filePath[0] == '/';
    }

    return filePath.size() > directoryPath.size() &&
        filePath.compare(0, directoryPath.size(), directoryPath) == 0 &&
        filePath[directoryPath.size()] == '/';
}

bool GitEngine::isInitialized() const {
    return repository != NULL;
}

bool GitEngine::isDetachedHead() const {
    ensureRepository();
    return repository->isDetachedHead();
}

void GitEngine::init() {
    if (repository != NULL) {
        throw std::runtime_error("Repository already initialized.");
    }

    repository = new Repository(fileSystem.pwd());
}

void GitEngine::add(const std::string& path) {
    ensureRepository();
    if (path.empty() ||
        (path != "." &&
         (path == ".." || path.find('/') != std::string::npos || path.find('\\') != std::string::npos))) {
        throw std::invalid_argument(
            "git add requires a file or directory name in the current directory."
        );
    }

    const std::string absolutePath = resolveAbsolutePath(path);
    const std::string& rootPath = repository->getRootPath();

    if (absolutePath != rootPath &&
        !isPathInsideDirectory(absolutePath, rootPath)) {
        throw std::runtime_error("Path is outside the repository: " + path);
    }

    if (fileSystem.fileExistsByAbsolutePath(absolutePath)) {
        const std::string relativePath =
            toRepositoryRelativePath(absolutePath);

        repository->addFileToStaging(
            relativePath,
            fileSystem.readFileByAbsolutePath(absolutePath)
        );
        return;
    }

    FileSnapshot absoluteSnapshot;

    try {
        absoluteSnapshot = fileSystem.snapshotFiles(absolutePath);
    } catch (const std::exception&) {
        const std::string relativePath =
            toRepositoryRelativePath(absolutePath);
        const FileSnapshot& headSnapshot =
            repository->getHeadCommitId() == -1 ?
                FileSnapshot() :
                repository->getCommitHistory().at(
                    repository->getHeadCommitId()
                ).getSnapshot();

        if (snapshotContains(headSnapshot, relativePath) ||
            snapshotContains(repository->getStagingArea(), relativePath)) {
            if (snapshotContains(headSnapshot, relativePath)) {
                repository->stageFileDeletion(relativePath);
            } else {
                repository->resetStagedFile(relativePath);
            }
            return;
        }

        throw std::runtime_error("Path does not exist: " + path);
    }

    FileSnapshot workingRelative;

    for (FileSnapshot::const_iterator it = absoluteSnapshot.begin();
         it != absoluteSnapshot.end(); ++it) {
        const std::string relativePath =
            toRepositoryRelativePath(it->first);
        workingRelative[relativePath] = it->second;
        repository->addFileToStaging(relativePath, it->second);
    }

    const std::string selectedPrefix = absolutePath == rootPath ? "" :
        toRepositoryRelativePath(absolutePath);

    FileSnapshot headSnapshot;

    if (repository->getHeadCommitId() != -1) {
        headSnapshot = repository->getCommitHistory().at(
            repository->getHeadCommitId()
        ).getSnapshot();
    }

    for (FileSnapshot::const_iterator it = headSnapshot.begin();
         it != headSnapshot.end(); ++it) {
        const bool selected = selectedPrefix.empty() ||
            (it->first.compare(0, selectedPrefix.size(), selectedPrefix) == 0 &&
             it->first.size() > selectedPrefix.size() &&
             it->first[selectedPrefix.size()] == '/');

        if (selected && !snapshotContains(workingRelative, it->first)) {
            repository->stageFileDeletion(it->first);
        }
    }

    std::vector<std::string> stagedPaths;
    const FileSnapshot& staging = repository->getStagingArea();

    for (FileSnapshot::const_iterator it = staging.begin();
         it != staging.end(); ++it) {
        const bool selected = selectedPrefix.empty() ||
            (it->first.compare(0, selectedPrefix.size(), selectedPrefix) == 0 &&
             it->first.size() > selectedPrefix.size() &&
             it->first[selectedPrefix.size()] == '/');

        if (selected && !snapshotContains(workingRelative, it->first) &&
            !snapshotContains(headSnapshot, it->first)) {
            stagedPaths.push_back(it->first);
        }
    }

    for (std::size_t i = 0; i < stagedPaths.size(); ++i) {
        repository->resetStagedFile(stagedPaths[i]);
    }
}

int GitEngine::commit(const std::string& message) {
    ensureRepository();
    return repository->createCommit(message, userConfig);
}

void GitEngine::reset(const std::string& path) {
    ensureRepository();
    if (path.empty() || path == "." || path == ".." ||
        path.find('/') != std::string::npos || path.find('\\') != std::string::npos) {
        throw std::invalid_argument(
            "git reset requires a file name in the current directory."
        );
    }

    const std::string absolutePath = resolveAbsolutePath(path);
    const std::string& rootPath = repository->getRootPath();

    if (absolutePath != rootPath &&
        !isPathInsideDirectory(absolutePath, rootPath)) {
        throw std::runtime_error("Path is outside the repository: " + path);
    }

    const std::string relativePath =
        toRepositoryRelativePath(absolutePath);
    repository->resetStagedFile(relativePath);
}

const std::string& GitEngine::getCurrentBranchName() const {
    ensureRepository();
    return repository->getHeadBranchName();
}

std::vector<std::string> GitEngine::listBranches() const {
    ensureRepository();

    std::vector<std::string> result;
    const std::map<std::string, Branch>& branches =
        repository->getBranches();

    for (std::map<std::string, Branch>::const_iterator it = branches.begin();
         it != branches.end(); ++it) {
        const bool isCurrent = !repository->isDetachedHead() &&
            it->first == repository->getHeadBranchName();

        result.push_back(
            std::string(isCurrent ? "* " : "  ") + it->first
        );
    }

    if (repository->isDetachedHead()) {
        result.insert(
            result.begin(),
            "* (HEAD detached at " +
                std::to_string(repository->getHeadCommitId()) + ")"
        );
    }

    return result;
}

void GitEngine::createBranch(const std::string& branchName) {
    ensureRepository();

    if (repository->isMergeInProgress()) {
        throw std::runtime_error(
            "Cannot create a branch while a merge is in progress."
        );
    }

    repository->createBranch(branchName);
}

void GitEngine::deleteBranch(const std::string& branchName) {
    ensureRepository();

    if (repository->isMergeInProgress()) {
        throw std::runtime_error(
            "Cannot delete a branch while a merge is in progress."
        );
    }

    repository->deleteBranch(branchName);
}

std::string GitEngine::checkout(const std::string& target) {
    ensureRepository();

    if (target.empty()) {
        throw std::invalid_argument("Checkout target cannot be empty.");
    }

    if (repository->hasBranch(target)) {
        if (!repository->isDetachedHead() &&
            repository->getHeadBranchName() == target) {
            return "Already on '" + target + "'";
        }

        repository->checkoutBranch(target, fileSystem);
        return "Switched to branch '" + target + "'";
    }

    int commitId = 0;
    for (std::size_t i = 0; i < target.size(); ++i) {
        const char character = target[i];
        if (character < '0' || character > '9') {
            throw std::runtime_error(
                "Branch or commit does not exist: " + target
            );
        }

        const int digit = character - '0';
        if (commitId > (INT_MAX - digit) / 10) {
            throw std::invalid_argument("Invalid commit ID: " + target);
        }
        commitId = commitId * 10 + digit;
    }

    repository->checkoutCommit(commitId, fileSystem);
    return "HEAD is now at " + std::to_string(commitId);
}

std::vector<std::string> GitEngine::diff(
    const std::string& fileName
) const {
    ensureRepository();
    return repository->diffFile(fileName, fileSystem);
}

std::vector<std::string> GitEngine::merge(
    const std::string& branchName
) {
    ensureRepository();

    std::vector<std::string> conflictedFiles;
    std::vector<std::string> modifyDeleteFiles;

    MergeResult result = repository->mergeBranch(
        branchName,
        fileSystem,
        userConfig,
        conflictedFiles,
        modifyDeleteFiles
    );

    std::vector<std::string> messages;

    if (result == MergeResult::ALREADY_UP_TO_DATE) {
        messages.push_back("Already up to date");
    } else if (result == MergeResult::FAST_FORWARD) {
        messages.push_back("Fast-forward");
    } else if (result == MergeResult::MERGED) {
        messages.push_back("Merge completed.");
    } else {
        for (std::size_t i = 0; i < conflictedFiles.size(); ++i) {
            const std::string& path = conflictedFiles[i];
            bool isModifyDelete = false;

            for (std::size_t j = 0; j < modifyDeleteFiles.size(); ++j) {
                if (modifyDeleteFiles[j] == path) {
                    isModifyDelete = true;
                    break;
                }
            }

            if (isModifyDelete) {
                messages.push_back(
                    "CONFLICT (modify/delete): " + path
                );
            } else {
                messages.push_back(
                    "CONFLICT (content): Merge conflict in " + path
                );
            }
        }

        messages.push_back(
            "Automatic merge failed; fix conflicts and then commit the result."
        );
    }

    return messages;
}

std::vector<std::string> GitEngine::status() const {
    ensureRepository();

    std::vector<std::string> result;
    const std::map<int, Commit>& history = repository->getCommitHistory();
    FileSnapshot headSnapshot;

    if (repository->getHeadCommitId() != -1) {
        headSnapshot = history.at(repository->getHeadCommitId()).getSnapshot();
    }

    const FileSnapshot& staging = repository->getStagingArea();
    const FileSnapshot workingAbsolute =
        fileSystem.snapshotFiles(repository->getRootPath());
    FileSnapshot working;

    for (FileSnapshot::const_iterator it = workingAbsolute.begin();
         it != workingAbsolute.end(); ++it) {
        working[toRepositoryRelativePath(it->first)] = it->second;
    }

    result.push_back(
        repository->isDetachedHead() ?
            "HEAD detached at " + std::to_string(repository->getHeadCommitId()) :
            "On branch " + repository->getHeadBranchName()
    );

    if (repository->isMergeInProgress()) {
        result.push_back("Merge in progress");
    }

    bool hasStagedChanges = false;

    for (FileSnapshot::const_iterator it = headSnapshot.begin();
         it != headSnapshot.end(); ++it) {
        FileSnapshot::const_iterator staged = staging.find(it->first);
        if (staged == staging.end() || staged->second != it->second) {
            hasStagedChanges = true;
            break;
        }
    }

    if (!hasStagedChanges) {
        for (FileSnapshot::const_iterator it = staging.begin();
             it != staging.end(); ++it) {
            if (!snapshotContains(headSnapshot, it->first)) {
                hasStagedChanges = true;
                break;
            }
        }
    }

    if (hasStagedChanges) {
        result.push_back("Staged changes:");

        for (FileSnapshot::const_iterator it = headSnapshot.begin();
             it != headSnapshot.end(); ++it) {
            FileSnapshot::const_iterator staged = staging.find(it->first);
            if (staged == staging.end()) {
                result.push_back("  deleted: " + it->first);
            } else if (staged->second != it->second) {
                result.push_back("  modified: " + it->first);
            }
        }

        for (FileSnapshot::const_iterator it = staging.begin();
             it != staging.end(); ++it) {
            if (!snapshotContains(headSnapshot, it->first)) {
                result.push_back("  new file: " + it->first);
            }
        }
    }

    bool hasUnstagedChanges = false;

    for (FileSnapshot::const_iterator it = staging.begin();
         it != staging.end(); ++it) {
        FileSnapshot::const_iterator current = working.find(it->first);
        if (current == working.end() || current->second != it->second) {
            hasUnstagedChanges = true;
            break;
        }
    }

    if (!hasUnstagedChanges) {
        for (FileSnapshot::const_iterator it = headSnapshot.begin();
             it != headSnapshot.end(); ++it) {
            if (snapshotContains(staging, it->first)) {
                continue;
            }

            FileSnapshot::const_iterator current = working.find(it->first);
            if (current != working.end() && current->second != it->second) {
                hasUnstagedChanges = true;
                break;
            }
        }
    }

    if (hasUnstagedChanges) {
        result.push_back("Modified (not staged):");

        for (FileSnapshot::const_iterator it = staging.begin();
             it != staging.end(); ++it) {
            FileSnapshot::const_iterator current = working.find(it->first);
            if (current == working.end()) {
                result.push_back("  deleted: " + it->first);
            } else if (current->second != it->second) {
                result.push_back("  modified: " + it->first);
            }
        }

        for (FileSnapshot::const_iterator it = headSnapshot.begin();
             it != headSnapshot.end(); ++it) {
            if (snapshotContains(staging, it->first)) {
                continue;
            }

            FileSnapshot::const_iterator current = working.find(it->first);
            if (current != working.end() && current->second != it->second) {
                result.push_back("  modified: " + it->first);
            }
        }
    }

    bool hasUntracked = false;

    for (FileSnapshot::const_iterator it = working.begin();
         it != working.end(); ++it) {
        if (!snapshotContains(staging, it->first) &&
            !snapshotContains(headSnapshot, it->first)) {
            if (!hasUntracked) {
                result.push_back("Untracked files:");
                hasUntracked = true;
            }
            result.push_back("  " + it->first);
        }
    }

    if (!hasStagedChanges && !hasUnstagedChanges && !hasUntracked &&
        !repository->isMergeInProgress()) {
        result.push_back("nothing to commit, working tree clean");
    }

    if (!repository->getUnresolvedConflicts().empty()) {
        result.push_back("Unmerged paths:");
        const std::set<std::string>& conflicts =
            repository->getUnresolvedConflicts();
        for (std::set<std::string>::const_iterator it = conflicts.begin();
             it != conflicts.end(); ++it) {
            result.push_back("  unresolved: " + *it);
        }
    }

    return result;
}

std::vector<std::string> GitEngine::log() const {
    ensureRepository();

    std::vector<std::string> result;
    const std::map<int, Commit>& history = repository->getCommitHistory();

    if (repository->getHeadCommitId() == -1) {
        result.push_back("No commits yet.");
        return result;
    }

    // Only commits reachable from HEAD belong to the current branch history.
    std::set<int> reachableCommits;
    std::vector<int> pending;
    pending.push_back(repository->getHeadCommitId());

    while (!pending.empty()) {
        const int currentId = pending.back();
        pending.pop_back();

        if (!repository->hasCommit(currentId) ||
            reachableCommits.find(currentId) != reachableCommits.end()) {
            continue;
        }

        reachableCommits.insert(currentId);

        const std::vector<int>& parents =
            history.at(currentId).getParentIds();

        for (std::size_t i = 0; i < parents.size(); ++i) {
            if (reachableCommits.find(parents[i]) ==
                reachableCommits.end()) {
                pending.push_back(parents[i]);
            }
        }
    }

    // Commit IDs increase globally, so descending IDs give the required
    // newest-to-oldest ordering after filtering by reachability.
    for (std::map<int, Commit>::const_reverse_iterator it = history.rbegin();
         it != history.rend(); ++it) {
        if (reachableCommits.find(it->first) == reachableCommits.end()) {
            continue;
        }

        const Commit& commitData = it->second;
        std::ostringstream line;
        line << "commit " << commitData.getId();
        result.push_back(line.str());
        result.push_back(
            "Author: " + commitData.getAuthorName() +
            " <" + commitData.getAuthorEmail() + ">"
        );

        char formattedDate[20] = "";
        const std::time_t timestamp = commitData.getTimestamp();
        const std::tm* localTime = std::localtime(&timestamp);

        if (localTime != NULL &&
            std::strftime(
                formattedDate,
                sizeof(formattedDate),
                "%Y-%m-%d %H:%M:%S",
                localTime
            ) > 0) {
            result.push_back(std::string("Date: ") + formattedDate);
        } else {
            result.push_back("Date: unavailable");
        }

        result.push_back(commitData.getMessage());
        result.push_back("");
    }

    return result;
}
