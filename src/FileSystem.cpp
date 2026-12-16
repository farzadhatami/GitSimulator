#include "FileSystem.h"

#include <algorithm>
#include <sstream>
#include <stdexcept>

FileSystem::FileSystem()
    : root_("", NULL), current_(&root_) {
}

void FileSystem::validateName(const std::string& name) {
    if (name.empty() || name == "." || name == "..") {
        throw std::runtime_error("Invalid file or directory name: " + name);
    }

    for (std::string::const_iterator it = name.begin();
         it != name.end(); ++it) {
        const char c = *it;

        const bool valid =
            (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '.' || c == '_';

        if (!valid) {
            throw std::runtime_error("Invalid file or directory name: " + name);
        }
    }
}

Directory* FileSystem::resolveDirectory(
    const std::string& path,
    bool createMissing
) {
    if (path.empty()) {
        throw std::runtime_error("Directory path cannot be empty.");
    }

    Directory* target = path[0] == '/' ? &root_ : current_;
    std::stringstream stream(path);
    std::string part;

    while (std::getline(stream, part, '/')) {
        if (part.empty() || part == ".") {
            continue;
        }

        if (part == "..") {
            if (target->getParent() != NULL) {
                target = target->getParent();
            }
            continue;
        }

        validateName(part);

        Directory* next = target->findDirectory(part);

        if (next == NULL) {
            if (!createMissing) {
                throw std::runtime_error("Directory not found: " + part);
            }

            if (target->hasEntry(part)) {
                throw std::runtime_error("A file blocks this directory path: " + part);
            }

            next = &target->createDirectory(part);
        }

        target = next;
    }

    return target;
}

std::string FileSystem::getDirectoryPath(
    const Directory* directory
) const {
    if (directory == &root_) {
        return "/";
    }

    std::vector<std::string> parts;
    const Directory* current = directory;

    while (current != NULL && current != &root_) {
        parts.push_back(current->getName());
        current = current->getParent();
    }

    std::string result;

    for (std::vector<std::string>::reverse_iterator it = parts.rbegin();
         it != parts.rend(); ++it) {
        result += "/" + *it;
    }

    return result.empty() ? "/" : result;
}

std::string FileSystem::pwd() const {
    return getDirectoryPath(current_);
}

void FileSystem::mkdir(const std::string& name) {
    validateName(name);
    current_->createDirectory(name);
}

void FileSystem::cd(const std::string& path) {
    current_ = resolveDirectory(path);
}

std::vector<std::string> FileSystem::ls() const {
    std::vector<std::string> result;

    const Directory::FileMap& files = current_->getFiles();
    const Directory::DirectoryMap& directories =
        current_->getDirectories();

    for (Directory::FileMap::const_iterator it = files.begin();
         it != files.end(); ++it) {
        result.push_back(it->first);
    }

    for (Directory::DirectoryMap::const_iterator it = directories.begin();
         it != directories.end(); ++it) {
        result.push_back(it->first);
    }

    std::sort(result.begin(), result.end());
    return result;
}

void FileSystem::touch(const std::string& name) {
    validateName(name);

    if (current_->findFile(name) != NULL) {
        return;
    }

    if (current_->hasEntry(name)) {
        throw std::runtime_error("A directory with this name already exists: " + name);
    }

    current_->createFile(name);
}

void FileSystem::echo(
    const std::string& text,
    const std::string& fileName,
    bool append
) {
    validateName(fileName);

    File* file = current_->findFile(fileName);

    if (file == NULL) {
        if (current_->hasEntry(fileName)) {
            throw std::runtime_error("A directory has this name: " + fileName);
        }

        file = &current_->createFile(fileName);
    }

    if (append) {
        file->appendLine(text);
    } else {
        FileContent content;
        content.push_back(text);
        file->setContent(content);
    }
}

FileContent FileSystem::cat(const std::string& fileName) const {
    Directory* directory = const_cast<Directory*>(current_);
    File* file = directory->findFile(fileName);

    if (file == NULL) {
        throw std::runtime_error("File not found: " + fileName);
    }

    return file->getContent();
}

void FileSystem::rm(const std::string& fileName) {
    validateName(fileName);

    if (current_->findFile(fileName) == NULL) {
        if (current_->findDirectory(fileName) != NULL) {
            throw std::runtime_error("Cannot remove a directory with rm: " + fileName);
        }

        throw std::runtime_error("File not found: " + fileName);
    }

    current_->removeFile(fileName);
}

FileContent FileSystem::readFileByAbsolutePath(
    const std::string& path
) {
    if (path.empty() || path[0] != '/') {
        throw std::runtime_error("An absolute virtual path is required.");
    }

    const std::string::size_type slash = path.find_last_of('/');

    if (slash == std::string::npos || slash == path.size() - 1) {
        throw std::runtime_error("Invalid file path: " + path);
    }

    const std::string parentPath =
        slash == 0 ? "/" : path.substr(0, slash);
    const std::string fileName = path.substr(slash + 1);

    validateName(fileName);

    Directory* parent = resolveDirectory(parentPath);
    File* file = parent->findFile(fileName);

    if (file == NULL) {
        throw std::runtime_error("File not found: " + path);
    }

    return file->getContent();
}

void FileSystem::writeFileByAbsolutePath(
    const std::string& path,
    const FileContent& content
) {
    if (path.empty() || path[0] != '/') {
        throw std::runtime_error("An absolute virtual path is required.");
    }

    const std::string::size_type slash = path.find_last_of('/');

    if (slash == std::string::npos || slash == path.size() - 1) {
        throw std::runtime_error("Invalid file path: " + path);
    }

    const std::string parentPath =
        slash == 0 ? "/" : path.substr(0, slash);
    const std::string fileName = path.substr(slash + 1);

    validateName(fileName);

    Directory* parent = resolveDirectory(parentPath, true);
    File* file = parent->findFile(fileName);

    if (file == NULL) {
        if (parent->hasEntry(fileName)) {
            throw std::runtime_error("A directory blocks this file path: " + path);
        }

        file = &parent->createFile(fileName);
    }

    file->setContent(content);
}

void FileSystem::removeFileByAbsolutePath(const std::string& path) {
    if (path.empty() || path[0] != '/') {
        throw std::runtime_error("An absolute virtual path is required.");
    }

    const std::string::size_type slash = path.find_last_of('/');

    if (slash == std::string::npos || slash == path.size() - 1) {
        throw std::runtime_error("Invalid file path: " + path);
    }

    const std::string parentPath =
        slash == 0 ? "/" : path.substr(0, slash);
    const std::string fileName = path.substr(slash + 1);

    validateName(fileName);

    Directory* parent = resolveDirectory(parentPath);
    parent->removeFile(fileName);
}

void FileSystem::removeEmptyDirectoryByAbsolutePath(
    const std::string& path
) {
    if (path.empty() || path[0] != '/') {
        throw std::runtime_error("An absolute virtual path is required.");
    }

    const std::string::size_type slash = path.find_last_of('/');

    if (slash == std::string::npos || slash == path.size() - 1) {
        throw std::runtime_error("Invalid directory path: " + path);
    }

    const std::string parentPath =
        slash == 0 ? "/" : path.substr(0, slash);
    const std::string directoryName = path.substr(slash + 1);

    validateName(directoryName);

    Directory* parent = resolveDirectory(parentPath);
    parent->removeEmptyDirectory(directoryName);
}

bool FileSystem::currentDirectoryIsWithinAbsolutePath(
    const std::string& path
) {
    if (path.empty() || path[0] != '/') {
        throw std::runtime_error("An absolute virtual path is required.");
    }

    Directory* target = resolveDirectory(path);
    Directory* current = current_;

    while (current != NULL) {
        if (current == target) {
            return true;
        }

        current = current->getParent();
    }

    return false;
}

bool FileSystem::fileExistsByAbsolutePath(const std::string& path) {
    if (path.empty() || path[0] != '/') {
        return false;
    }

    const std::string::size_type slash = path.find_last_of('/');

    if (slash == std::string::npos || slash == path.size() - 1) {
        return false;
    }

    try {
        const std::string parentPath =
            slash == 0 ? "/" : path.substr(0, slash);
        const std::string fileName = path.substr(slash + 1);

        validateName(fileName);
        Directory* parent = resolveDirectory(parentPath);

        return parent->findFile(fileName) != NULL;
    } catch (const std::exception&) {
        return false;
    }
}

void FileSystem::collectSnapshot(
    const Directory& directory,
    const std::string& absolutePath,
    FileSnapshot& result
) const {
    const Directory::FileMap& files = directory.getFiles();

    for (Directory::FileMap::const_iterator it = files.begin();
         it != files.end(); ++it) {
        const std::string filePath =
            absolutePath == "/" ? "/" + it->first :
            absolutePath + "/" + it->first;

        result[filePath] = it->second->getContent();
    }

    const Directory::DirectoryMap& directories =
        directory.getDirectories();

    for (Directory::DirectoryMap::const_iterator it = directories.begin();
         it != directories.end(); ++it) {
        const std::string childPath =
            absolutePath == "/" ? "/" + it->first :
            absolutePath + "/" + it->first;

        collectSnapshot(*it->second, childPath, result);
    }
}

void FileSystem::collectDirectoryPaths(
    const Directory& directory,
    const std::string& absolutePath,
    std::vector<std::string>& result
) const {
    const Directory::DirectoryMap& directories =
        directory.getDirectories();

    for (Directory::DirectoryMap::const_iterator it = directories.begin();
         it != directories.end(); ++it) {
        const std::string childPath =
            absolutePath == "/" ? "/" + it->first :
            absolutePath + "/" + it->first;

        result.push_back(childPath);
        collectDirectoryPaths(*it->second, childPath, result);
    }
}

FileSnapshot FileSystem::snapshotFiles(
    const std::string& directoryPath
) {
    Directory* directory = resolveDirectory(directoryPath);
    FileSnapshot result;

    collectSnapshot(
        *directory,
        getDirectoryPath(directory),
        result
    );

    return result;
}

std::vector<std::string> FileSystem::snapshotDirectories(
    const std::string& directoryPath
) {
    Directory* directory = resolveDirectory(directoryPath);
    std::vector<std::string> result;

    collectDirectoryPaths(
        *directory,
        getDirectoryPath(directory),
        result
    );

    return result;
}
