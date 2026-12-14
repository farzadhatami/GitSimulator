#ifndef FILE_H
#define FILE_H

#include "Types.h"
#include <string>

class File {
private:
    std::string name_;
    FileContent content_;

public:
    explicit File(const std::string& name);

    const std::string& getName() const;
    const FileContent& getContent() const;

    void setContent(const FileContent& content);
    void appendLine(const std::string& line);
};

#endif
