# GitSimulator Architecture

## Scope
Phase 1 and Phase 2 only.
The virtual filesystem and Git data are stored in memory.
No persistence or Phase 3/4 features.

## Core Classes

### FileSystem
- Owns the virtual root and current directory.
- Implements pwd, mkdir, cd, ls, touch, echo, cat, and rm.
- Provides file lookup and workspace snapshots.
- Stores file content as vector<string>.

### File and Directory
- Represent text files and directories.
- Directory owns its child files and subdirectories.
- Empty directories are excluded from commit snapshots.

### UserConfig
- Stores the configured username and email.
- Is independent of Repository.
- Can be configured before git init.

### Repository
- Owns the staging snapshot, commits, branches, and HEAD.
- Maintains commit IDs sequentially, starting at 1 per repository.
- Stores commit snapshots and parent commit IDs.

### Commit
- Stores ID, parent IDs, message, author, email,
  timestamp, and a complete tracked-file snapshot.

### Branch
- Stores a branch name and its target commit ID.

### GitEngine
- Implements Git operations required by Phase 1 and Phase 2.
- Coordinates FileSystem, Repository, and UserConfig.
- Handles add, reset, commit, status, log, branch,
  checkout, diff, merge, and conflict resolution.

### CommandParser
- Parses commands and arguments.
- Preserves quoted text, including echo content.

### Application
- Owns the application lifecycle and command loop.
- Coordinates CommandParser, FileSystem, UserConfig, and GitEngine.
- Catches command exceptions and continues execution.

## Design Rules
- C++11.
- Classes only; do not use struct.
- Separate header and source files.
- Encapsulation and clear public interfaces.
- Use exceptions for command errors.
- Use ordered containers where deterministic output is required.
- Commit snapshots contain file paths relative to repository root.
- Merge commits have two parent IDs.
- All phase 1 and 2 data remains in memory.

## Collaboration Boundaries
- FileSystem implementation: Farzad.
- Repository and Git data model: Mohammad.
- Public interfaces and integration: both members.
- Changes enter main through reviewed Pull Requests.
