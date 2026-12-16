# GitSimulator

An educational Git and GitHub simulator implemented in C++11 for the Advanced Programming course at Shahid Rajaee Teacher Training University.

## Project Scope

This repository contains Phase 1 and Phase 2 of the assignment.

### Phase 1
- In-memory workspace and hierarchical file system
- Repository initialization
- Staging area
- Commit creation and history
- Status and log commands

### Phase 2
- Branch management
- Checkout and detached HEAD
- File diff
- Branch merging
- Merge conflict handling and resolution

Phase 3 and Phase 4 are outside the current project scope.

## Technologies

- C++11
- GCC / MinGW-w64
- Windows 11
- Git and GitHub
- Visual Studio Code

## Build

Open PowerShell in the project root and run:

```powershell
.\build.ps1
```

The executable is created at `build/GitSimulator.exe`.

## Run

```powershell
.\build\GitSimulator.exe
```

Enter `exit` to leave the simulator.

## Tests

Test source files are located in the `tests` directory. They are standalone C++ test programs and can be compiled with GCC/MinGW using the shared project source files, excluding `src/main.cpp`.

The test suite covers the file system, GitEngine operations, repository behavior, checkout, diff, branching, and merge scenarios.

## Project Structure

- `include/`: Header files
- `src/`: Application and implementation source files
- `tests/`: Standalone test programs
- `docs/`: Architecture, interfaces, and UML documentation
- `build.ps1`: Windows build script

## Team Members

- Farzad Hatami — [@farzadhatami](https://github.com/farzadhatami)
- Mohammad ShahPasand — [@CalledMMD](https://github.com/CalledMMD)

Both members' contributions are preserved in the project history.

## Important Note

The Git simulator is an independent in-memory application. It does not use the real Git repository to implement its simulated commits, branches, staging area, or merge operations.

Real Git and GitHub are used separately for source-code collaboration and version control.
