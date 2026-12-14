#include "FileSystem.h"

#include <iostream>
#include <stdexcept>

int main() {
    try {
        FileSystem fs;

        if (fs.pwd() != "/") {
            throw std::runtime_error("Initial directory must be root.");
        }

        fs.mkdir("project");
        fs.cd("project");

        fs.touch("readme.txt");
        fs.echo("First line", "readme.txt", false);
        fs.echo("Second line", "readme.txt", true);

        FileContent content = fs.cat("readme.txt");

        if (content.size() != 2 ||
            content[0] != "First line" ||
            content[1] != "Second line") {
            throw std::runtime_error("File content test failed.");
        }

        fs.mkdir("src");
        fs.cd("src");

        if (fs.pwd() != "/project/src") {
            throw std::runtime_error("Directory navigation test failed.");
        }

        fs.cd("..");
        fs.rm("readme.txt");

        std::vector<std::string> entries = fs.ls();

        if (entries.size() != 1 || entries[0] != "src") {
            throw std::runtime_error("Directory listing test failed.");
        }

        bool missingFileDetected = false;

        try {
            fs.cat("missing.txt");
        } catch (const std::exception&) {
            missingFileDetected = true;
        }

        if (!missingFileDetected) {
            throw std::runtime_error("Missing file error test failed.");
        }

        FileSnapshot snapshot = fs.snapshotFiles("/project");

        if (!snapshot.empty()) {
            throw std::runtime_error("Empty directory snapshot test failed.");
        }

        std::cout << "All FileSystem tests passed." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
