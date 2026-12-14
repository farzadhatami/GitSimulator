#include "File.h"

File::File(const std::string& name) : name_(name) {
}

const std::string& File::getName() const {
    return name_;
}

const FileContent& File::getContent() const {
    return content_;
}

void File::setContent(const FileContent& content) {
    content_ = content;
}

void File::appendLine(const std::string& line) {
    content_.push_back(line);
}
