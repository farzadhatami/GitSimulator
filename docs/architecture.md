# GitSimulator Architecture

## 1. Scope

The application implements Phase 1 and Phase 2 of the assignment.

The simulated workspace, repository data, staging area, commits, branches, and merge state are maintained in memory. The application does not persist simulator data to disk.

Phase 3 and Phase 4 are outside the current implementation scope.

## 2. Main Components

### FileSystem
- Owns the virtual root directory and current working directory.
- Implements `pwd`, `mkdir`, `cd`, `ls`, `touch`, `echo`, `cat`, and `rm`.
- Resolves virtual directory paths.
- Provides file access by absolute virtual path for repository operations.
- Creates recursive file snapshots.
- Stores file content as `std::vector<std::string>`.

### Directory
- Represents a directory in the virtual file system.
- Owns its child files and subdirectories.
- Provides lookup, creation, and removal operations.
- Removes directories only when they are empty.

### File
- Represents a text file in the virtual file system.
- Stores its content as lines of text.
- Supports replacing and appending file content.

### UserConfig
- Stores the configured username and email.
- Is independent of the Repository.
- Can be configured before repository initialization.

### Repository
- Maintains repository initialization state and root path.
- Owns the staging snapshot, commit history, branches, and HEAD state.
- Maintains detached HEAD and merge state.
- Tracks unresolved merge conflicts.
- Assigns sequential commit IDs starting at 1 for each repository.
- Stores tracked file snapshots using paths relative to the repository root.

### Commit
- Stores the commit ID, message, author identity, timestamp, and tracked-file snapshot.
- Stores parent commit references.
- Supports ordinary commits and merge commits with two parents.

### Branch
- Represents a named branch and its target commit.

### GitEngine
- Coordinates FileSystem, Repository, and UserConfig.
- Implements the simulator's Git operations.
- Handles staging, commit creation, status, and history.
- Implements branch, checkout, diff, merge, and conflict-related operations.
- Converts paths between the current working directory, absolute virtual paths, and repository-relative paths.

### Command-line interface

The command-line interface is implemented in `src/main.cpp`.

- Helper functions parse command arguments and quoted text.
- Command execution is dispatched through functions in the source file.
- The main loop reads commands and prints the `$` prompt.
- Exceptions are caught at the command loop so an invalid command does not terminate the application.
- The `exit` command ends the loop.

`Application` and `CommandParser` are not separate classes in the current implementation.

## 3. Main Relationships

- FileSystem owns the virtual root Directory.
- Directory owns its child File and Directory objects.
- GitEngine coordinates FileSystem, Repository, and UserConfig.
- Repository maintains Commit and Branch data.
- Branch identifies the commit at the branch tip.
- Commit records its parent commit references and file snapshot.

See [class-diagram.md](class-diagram.md) for the UML class diagram.

## 4. Design Rules

- Use C++11.
- Use classes; do not use `struct`.
- Keep declarations in header files and implementations in source files.
- Encapsulate internal state behind public interfaces.
- Use exceptions for invalid operations.
- Use ordered containers where deterministic output is required.
- Store commit snapshot paths relative to the repository root.
- Omit empty directories from commit file snapshots.
- Keep simulator data in memory during Phase 1 and Phase 2.

## 5. Collaboration

The project was developed collaboratively by Farzad Hatami and Mohammad ShahPasand. Their existing contributions and commit history are preserved.

Changes are integrated into the main branch through reviewed pull requests.
