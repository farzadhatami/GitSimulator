# GitSimulator Architecture

## Scope
Phase 1 and Phase 2 only.
The simulated filesystem and Git data are stored in memory.
No persistence, remote simulation, GUI, or Phase 3/4 features.

## Core Classes

### FileSystem
- Owns the virtual root and current directory.
- Implements pwd, mkdir, cd, ls, touch, echo, cat, and rm.
- Provides file lookup and workspace snapshots.

### File and Directory
- Represent text files and directories.
- File content is stored as vector<string>.
- Directory owns its child files and directories.

### Repository
- Owns staging data, commits, branches, HEAD, and user configuration.
- Provides repository initialization and state access.

### Commit
- Stores sequential ID, parent commit IDs, message, author,
  email, timestamp, and a complete tracked-file snapshot.

### Branch
- Stores a branch name and its target commit ID.

### GitEngine
- Implements Git operations required by Phase 1 and Phase 2.
- Coordinates FileSystem and Repository.
- Handles checkout, diff, merge, and conflict resolution.

### CommandParser
- Parses commands and arguments.
- Preserves quoted text, including echo content.

### Application
- Runs the command prompt loop.
- Dispatches parsed commands.
- Catches exceptions and continues execution.

## Design Rules
- C++11.
- Classes only; do not use struct.
- Separate header and source files.
- Encapsulation and clear public interfaces.
- Use exceptions for command errors.
- Use ordered containers where deterministic output is required.
- Empty directories are excluded from commit snapshots.
- Commit IDs start at 1 and increase per repository.
- Merge commits have two parent IDs.

## Collaboration Boundaries
- FileSystem implementation: Farzad.
- Repository and Git data model: Mohammad.
- Public interfaces and integration: both members.
- Changes enter main through reviewed Pull Requests.
