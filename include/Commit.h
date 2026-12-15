
#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include <vector>
#include <ctime>
#include "Types.h"

class Commit {
private:
    int id;
    std::vector<int> parentIds;
    std::string message;
    std::string authorName;
    std::string authorEmail;
    std::time_t timestamp;
    FileSnapshot snapshot;

public:
    Commit(
        int id,
        const std::vector<int>& parentIds,
        const std::string& message,
        const std::string& authorName,
        const std::string& authorEmail,
        std::time_t timestamp,
        const FileSnapshot& snapshot
    );

    int getId() const;
    const std::vector<int>& getParentIds() const;

    const std::string& getMessage() const;
    const std::string& getAuthorName() const;
    const std::string& getAuthorEmail() const;

    std::time_t getTimestamp() const;
    const FileSnapshot& getSnapshot() const;
};

#endif
