
#include "Repository.h"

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
