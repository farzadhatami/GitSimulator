# GitSimulator UML Class Diagram

The diagram shows the main classes and their high-level relationships in the current Phase 1 and Phase 2 implementation.

```mermaid
classDiagram
    class FileSystem {
        -Directory root_
        -Directory current_
        +pwd()
        +mkdir(name)
        +cd(path)
        +ls()
        +touch(name)
        +echo(text, fileName, append)
        +cat(fileName)
        +rm(fileName)
        +snapshotFiles(path)
        +snapshotDirectories(path)
    }

    class Directory {
        -string name_
        -Directory parent_
        -FileMap files_
        -DirectoryMap directories_
        +findFile(name)
        +findDirectory(name)
        +createFile(name)
        +createDirectory(name)
        +removeFile(name)
        +removeEmptyDirectory(name)
    }

    class File {
        -string name_
        -FileContent content_
        +getContent()
        +setContent(content)
        +appendLine(line)
    }

    class GitEngine {
        -FileSystem fileSystem
        -Repository repository
        -UserConfig userConfig
        +init()
        +add(path)
        +reset(path)
        +commit(message)
        +status()
        +log()
        +createBranch(name)
        +checkout(target)
        +diff(path)
        +merge(branch)
    }

    class Repository {
        -FileSnapshot staging
        -CommitHistory commits
        -BranchMap branches
        -HEAD state
        -MergeState mergeState
    }

    class Commit {
        -int id
        -string message
        -string author
        -string email
        -string timestamp
        -FileSnapshot snapshot
        -parent commit references
    }

    class Branch {
        -string name
        -int targetCommitId
    }

    class UserConfig {
        -string userName
        -string userEmail
        +setUserName(name)
        +setUserEmail(email)
    }

    FileSystem *-- Directory : owns root
    Directory *-- File : owns files
    Directory *-- Directory : owns subdirectories
    GitEngine --> FileSystem : uses
    GitEngine --> Repository : coordinates
    GitEngine --> UserConfig : reads identity
    Repository o-- Commit : maintains history
    Repository o-- Branch : maintains branches
    Branch --> Commit : points to tip
    Commit --> Commit : parent references
```

The command-line loop and command parsing helpers are implemented as functions in `src/main.cpp`; they are not represented as separate classes.
