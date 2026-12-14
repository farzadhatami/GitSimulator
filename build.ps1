$ErrorActionPreference = "Stop"

$sourceFiles = Get-ChildItem -Path "src" -Filter "*.cpp" -File |
    Sort-Object FullName

if ($sourceFiles.Count -eq 0) {
    throw "No C++ source files found in src."
}

New-Item -ItemType Directory -Force -Path "build" | Out-Null

$arguments = @(
    "-std=c++11",
    "-Wall",
    "-Wextra",
    "-pedantic",
    "-I", "include"
)

$arguments += $sourceFiles.FullName
$arguments += @("-o", "build/GitSimulator.exe")

Write-Host "Compiling GitSimulator..."
& g++ @arguments

if ($LASTEXITCODE -ne 0) {
    throw "Compilation failed."
}

Write-Host "Build completed successfully."
