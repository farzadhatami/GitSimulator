# Module Interface Contract

## 1. Shared Data Types

The following types are shared between FileSystem and Repository:

- FileContent: std::vector<std::string>
- FileSnapshot: std::map<std::string, FileContent>

Snapshot keys stored in Repository are paths relative to repository root.

## 2. FileSystem Module

Owner: Farzad Hatami

Responsibilities:
- Maintain the virtual filesystem tree.
- Maintain the current working directory.
- Implement pwd, mkdir, cd, ls, touch, echo, cat, and rm.
- Validate file and directory names.
- Provide file access for GitEngine.
- Support reading, writing, and removing files by absolute virtual path.
- Provide recursive file snapshots for a requested directory.

Git-related boundary:
- FileSystem does not implement Git commands.
- FileSystem does not store commits, branches, HEAD, or staging data.
- FileSystem snapshot paths are absolute virtual paths.
- GitEngine converts these paths to repository-relative paths.

## 3. Repository Module

Owner: Mohammad ShahPasand

Responsibilities:
- Maintain repository initialization state and root path.
- Maintain staging snapshot.
- Maintain commit history.
- Maintain branches and HEAD state.
- Maintain detached HEAD state.
- Maintain merge state and unresolved conflicts.
- Provide controlled access to repository data.

Data rules:
- Staging and commit snapshots use repository-relative paths.
- Commit IDs start at 1 and increase per repository.
- A merge commit stores two parent IDs.
- Repository does not own the virtual filesystem.
- Repository does not own global user configuration.

## 4. UserConfig Module

Responsibilities:
- Store current user's name and email.
- Allow configuration before repository initialization.
- Provide configured identity to GitEngine when creating commits.

UserConfig is independent of Repository.

## 5. GitEngine Module

Responsibilities:
- Coordinate FileSystem, Repository, and UserConfig.
- Implement Git commands required by Phase 1 and Phase 2.
- Convert paths between working-directory, absolute virtual, and repository-relative forms.
- Update staging and commit snapshots.
- Implement branch, checkout, diff, merge, and conflict resolution.

GitEngine must not directly modify private data of other classes.

## 6. Application and CommandParser

Application:
- Owns the main command loop.
- Coordinates command execution.
- Catches exceptions and continues after invalid commands.

CommandParser:
- Parses commands and arguments.
- Preserves quoted text.
- Reports invalid command syntax through exceptions.

## 7. General Rules

- C++11 only.
- No struct.
- Separate header and source files.
- Private data with controlled public interfaces.
- Use std::map where deterministic ordering is required.
- Use exceptions for invalid operations.
- No disk persistence in Phase 1 or Phase 2.
- No Phase 3 or Phase 4 implementation.
