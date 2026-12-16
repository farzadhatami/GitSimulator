# Module Interface Contract

This document describes the responsibilities and data boundaries of the current implementation. It is a module-level contract, not a list of every public method signature.

## 1. Shared Data Types

The main shared data types include:

- `FileContent`: `std::vector<std::string>`
- `FileSnapshot`: a mapping from file paths to file contents.

Repository staging and commit snapshots use paths relative to the repository root. FileSystem operations use virtual file-system paths.

## 2. FileSystem Module

Responsibilities:

- Maintain the virtual directory tree and current working directory.
- Implement `pwd`, `mkdir`, `cd`, `ls`, `touch`, `echo`, `cat`, and `rm`.
- Validate file and directory names.
- Provide file access for GitEngine.
- Support reading, writing, and removing files by absolute virtual path.
- Provide recursive file snapshots.
- Provide directory-path snapshots for repository checkout and merge operations.

Boundary rules:

- FileSystem does not implement Git commands.
- FileSystem does not store commits, branches, HEAD, or staging data.
- FileSystem owns the virtual workspace.
- Empty directories are not included in commit file snapshots.

## 3. Directory and File Modules

Directory responsibilities:

- Own child files and subdirectories.
- Provide entry lookup and creation.
- Remove files.
- Remove directories only when they are empty.

File responsibilities:

- Store a file name and its line-based content.
- Replace or append content through the supported interface.

## 4. Repository Module

Responsibilities:

- Maintain repository initialization state and root path.
- Maintain the staging snapshot.
- Maintain commit history.
- Maintain branches and HEAD state.
- Maintain detached HEAD state.
- Maintain merge state and unresolved conflicts.
- Provide controlled access to repository data.

Data rules:

- Staging and commit snapshots use repository-relative paths.
- Commit IDs start at 1 and increase sequentially within a repository.
- A merge commit records two parent commit references.
- Repository does not own the virtual file system.
- Repository does not own global user configuration.

## 5. Commit and Branch Modules

Commit responsibilities:

- Store commit metadata and tracked-file snapshot.
- Store parent commit references.

Branch responsibilities:

- Store a branch name.
- Identify the commit at the branch tip.

## 6. UserConfig Module

Responsibilities:

- Store the current user's name and email.
- Allow configuration before repository initialization.
- Provide the configured identity to GitEngine when creating commits.

UserConfig is independent of Repository.

## 7. GitEngine Module

Responsibilities:

- Coordinate FileSystem, Repository, and UserConfig.
- Implement Git commands required by Phase 1 and Phase 2.
- Convert paths between working-directory, absolute virtual, and repository-relative forms.
- Update staging and commit snapshots.
- Implement branch, checkout, diff, merge, and conflict-related operations.

Boundary rules:

- GitEngine uses the public interfaces of collaborating classes.
- Repository owns repository state; GitEngine coordinates operations on that state.
- FileSystem remains responsible for virtual workspace operations.

## 8. Command-line Interface

The command-line interface is implemented in `src/main.cpp`, not as separate Application or CommandParser classes.

Responsibilities:

- Read user commands.
- Parse command arguments and quoted text using helper functions.
- Dispatch commands to FileSystem and GitEngine.
- Catch command exceptions and continue the command loop.
- Stop the application when `exit` is entered.

## 9. General Rules

- C++11 only.
- Do not use `struct`.
- Separate header and source files.
- Keep data members encapsulated.
- Use exceptions for invalid operations.
- Use ordered containers where deterministic ordering is required.
- No disk persistence for simulator data in Phase 1 or Phase 2.
- Do not implement Phase 3 or Phase 4 features as part of this scope.
