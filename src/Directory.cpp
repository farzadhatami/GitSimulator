#include "Directory.h"
#include <stdexcept>

Directory::Directory(const std::string& name, Directory* parent)
    : name_(name), parent_(parent) {
}

const std::string& Directory::getName() const {
    return name_;
}

Directory* Directory::getParent() const {
    return parent_;
}

File* Directory::findFile(const std::string& name) {
    FileMap::iterator it = files_.find(name);
    return it == files_.end() ? NULL : it->second.get();
}

Directory* Directory::findDirectory(const std::string& name) {
    DirectoryMap::iterator it = directories_.find(name);
    return it == directories_.end() ? NULL : it->second.get();
}

const Directory::FileMap& Directory::getFiles() const {
    return files_;
}

const Directory::DirectoryMap& Directory::getDirectories() const {
    return directories_;
}

bool Directory::hasEntry(const std::string& name) const {
    return files_.find(name) != files_.end() ||
           directories_.find(name) != directories_.end();
}

File& Directory::createFile(const std::string& name) {
    if (hasEntry(name)) {
        throw std::runtime_error("An entry with this name already exists: " + name);
    }

    files_[name].reset(new File(name));
    return *files_[name];
}

Directory& Directory::createDirectory(const std::string& name) {
    if (hasEntry(name)) {
        throw std::runtime_error("An entry with this name already exists: " + name);
    }

    directories_[name].reset(new Directory(name, this));
    return *directories_[name];
}

void Directory::removeFile(const std::string& name) {
    FileMap::iterator it = files_.find(name);

    if (it == files_.end()) {
        throw std::runtime_error("File not found: " + name);
    }

    files_.erase(it);
}

void Directory::removeEmptyDirectory(const std::string& name) {
    DirectoryMap::iterator it = directories_.find(name);

    if (it == directories_.end()) {
        throw std::runtime_error("Directory not found: " + name);
    }

    if (!it->second->getFiles().empty() ||
        !it->second->getDirectories().empty()) {
        throw std::runtime_error(
            "Cannot remove a non-empty directory: " + name
        );
    }

    directories_.erase(it);
}
