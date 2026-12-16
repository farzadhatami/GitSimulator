#ifndef FILE_SYSTEM_H
#define FILE_SYSTEM_H

#include "Directory.h"
#include "Types.h"
#include <string>
#include <vector>

class FileSystem {
private:
    Directory root_;
    Directory* current_;

    static void validateName(const std::string& name);

    Directory* resolveDirectory(
        const std::string& path,
        bool createMissing = false
    );

    std::string getDirectoryPath(const Directory* directory) const;

    void collectSnapshot(
        const Directory& directory,
        const std::string& absolutePath,
        FileSnapshot& result
    ) const;

    void collectDirectoryPaths(
        const Directory& directory,
        const std::string& absolutePath,
        std::vector<std::string>& result
    ) const;

public:
    FileSystem();

    FileSystem(const FileSystem&) = delete;
    FileSystem& operator=(const FileSystem&) = delete;

    std::string pwd() const;
    void mkdir(const std::string& name);
    void cd(const std::string& path);
    std::vector<std::string> ls() const;

    void touch(const std::string& name);
    void echo(
        const std::string& text,
        const std::string& fileName,
        bool append
    );
    FileContent cat(const std::string& fileName) const;
    void rm(const std::string& fileName);

    FileContent readFileByAbsolutePath(const std::string& path);
    void writeFileByAbsolutePath(
        const std::string& path,
        const FileContent& content
    );
    void removeFileByAbsolutePath(const std::string& path);
    void removeEmptyDirectoryByAbsolutePath(const std::string& path);
    bool currentDirectoryIsWithinAbsolutePath(const std::string& path);
    bool fileExistsByAbsolutePath(const std::string& path);

    FileSnapshot snapshotFiles(const std::string& directoryPath);
    std::vector<std::string> snapshotDirectories(
        const std::string& directoryPath
    );
};

#endif
