
#include "Branch.h"

Branch::Branch(const std::string& name, int commitId)
    : name(name), commitId(commitId) {
}

const std::string& Branch::getName() const {
    return name;
}

int Branch::getCommitId() const {
    return commitId;
}

void Branch::setCommitId(int newCommitId) {
    commitId = newCommitId;
}
