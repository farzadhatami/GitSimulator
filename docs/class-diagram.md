# Class Diagram

This diagram reflects the class structure and relationships implemented in the current source code.

```mermaid
classDiagram
    class FileSystem {
        -Directory root_
        -Directory* current_
        +pwd() string
        +mkdir(name) void
        +cd(path) void
        +ls() vector~string~
        +touch(name) void
        +echo(text, fileName, append) void
        +cat(fileName) FileContent
        +rm(fileName) void
        +snapshotFiles(path) FileSnapshot
        +snapshotDirectories(path) vector~string~
    }

    class Directory {
        -string name_
        -Directory* parent_
        -FileMap files_
        -DirectoryMap directories_
        +getName() const string&
        +getParent() Directory*
        +findFile(name) File*
        +findDirectory(name) Directory*
        +createFile(name) File&
        +createDirectory(name) Directory&
        +removeFile(name) void
        +removeEmptyDirectory(name) void
    }

    class File {
        -string name_
        -FileContent content_
        +getName() const string&
        +getContent() const FileContent&
        +setContent(content) void
        +appendLine(line) void
    }

    class GitEngine {
        -FileSystem& fileSystem
        -UserConfig& userConfig
        -Repository* repository
        +isInitialized() bool
        +isDetachedHead() bool
        +init() void
        +add(path) void
        +commit(message) int
        +reset(path) void
        +getCurrentBranchName() const string&
        +listBranches() vector~string~
        +createBranch(name) void
        +deleteBranch(name) void
        +checkout(target) string
        +diff(fileName) vector~string~
        +merge(branchName) vector~string~
        +status() vector~string~
        +log() vector~string~
    }

    class Repository {
        -string rootPath
        -FileSnapshot stagingArea
        -map~int, Commit~ commitHistory
        -map~string, Branch~ branches
        -string headBranchName
        -int headCommitId
        -bool detachedHead
        -int nextCommitId
        -bool mergeInProgress
        -int mergeTargetCommitId
        -set~string~ unresolvedConflicts
    }

    class Commit {
        -int id
        -vector~int~ parentIds
        -string message
        -string authorName
        -string authorEmail
        -time_t timestamp
        -FileSnapshot snapshot
        +getId() int
        +getParentIds() const vector~int~&
        +getMessage() const string&
        +getAuthorName() const string&
        +getAuthorEmail() const string&
        +getTimestamp() time_t
        +getSnapshot() const FileSnapshot&
    }

    class Branch {
        -string name
        -int commitId
        +getName() const string&
        +getCommitId() int
        +setCommitId(commitId) void
    }

    class UserConfig {
        -string userName
        -string userEmail
        +setUserName(name) void
        +setUserEmail(email) void
        +getUserName() const string&
        +getUserEmail() const string&
        +isConfigured() bool
    }

    class MergeResult {
        <<enumeration>>
        ALREADY_UP_TO_DATE
        FAST_FORWARD
        MERGED
        CONFLICTS
    }

    FileSystem *-- Directory : owns root_
    Directory *-- File : owns files via unique_ptr
    Directory *-- Directory : owns child directories
    Directory --> Directory : parent_ non-owning pointer

    GitEngine --> FileSystem : reference
    GitEngine --> UserConfig : reference
    GitEngine --> Repository : pointer

    Repository *-- Commit : stores by value
    Repository *-- Branch : stores by value
    Repository ..> FileSystem : filesystem operations
    Repository ..> UserConfig : commit author information
    Repository ..> MergeResult : returns merge result

    Branch ..> Commit : stores commitId as integer
```

The following type aliases are defined in `include/Types.h` (they are not a separate class):

- `FileContent`: `std::vector<std::string>`
- `FileSnapshot`: `std::map<std::string, FileContent>`

The command-line loop and command parsing helpers are implemented as functions in `src/main.cpp`; they are not represented as separate classes.
