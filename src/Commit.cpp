
#include "Commit.h"

Commit::Commit(
    int id,
    const std::vector<int>& parentIds,
    const std::string& message,
    const std::string& authorName,
    const std::string& authorEmail,
    std::time_t timestamp,
    const FileSnapshot& snapshot
)
    : id(id),
      parentIds(parentIds),
      message(message),
      authorName(authorName),
      authorEmail(authorEmail),
      timestamp(timestamp),
      snapshot(snapshot) {
}

int Commit::getId() const {
    return id;
}

const std::vector<int>& Commit::getParentIds() const {
    return parentIds;
}

const std::string& Commit::getMessage() const {
    return message;
}

const std::string& Commit::getAuthorName() const {
    return authorName;
}

const std::string& Commit::getAuthorEmail() const {
    return authorEmail;
}

std::time_t Commit::getTimestamp() const {
    return timestamp;
}

const FileSnapshot& Commit::getSnapshot() const {
    return snapshot;
}
