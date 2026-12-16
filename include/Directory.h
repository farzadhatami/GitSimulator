#ifndef DIRECTORY_H
#define DIRECTORY_H

#include "File.h"
#include <map>
#include <memory>
#include <string>

class Directory {
public:
    typedef std::map<std::string, std::unique_ptr<File> > FileMap;
    typedef std::map<std::string, std::unique_ptr<Directory> > DirectoryMap;

private:
    std::string name_;
    Directory* parent_;
    FileMap files_;
    DirectoryMap directories_;

    Directory(const Directory&);
    Directory& operator=(const Directory&);

public:
    Directory(const std::string& name, Directory* parent);

    const std::string& getName() const;
    Directory* getParent() const;

    File* findFile(const std::string& name);
    Directory* findDirectory(const std::string& name);

    const FileMap& getFiles() const;
    const DirectoryMap& getDirectories() const;

    bool hasEntry(const std::string& name) const;

    File& createFile(const std::string& name);
    Directory& createDirectory(const std::string& name);

    void removeFile(const std::string& name);
    void removeEmptyDirectory(const std::string& name);
};

#endif
