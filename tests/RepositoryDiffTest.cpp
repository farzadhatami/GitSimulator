
#include "FileSystem.h"
#include "Repository.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>
#include <vector>

void assertEqual(
    const std::vector<std::string>& actual,
    const std::vector<std::string>& expected,
    const std::string& testName
) {
    if (actual != expected) {
        throw std::runtime_error(
            testName + " failed."
        );
    }
}

int main() {
    try {
        FileSystem fileSystem;

        fileSystem.mkdir("project");
        fileSystem.cd("project");

        Repository repository(fileSystem.pwd());

        UserConfig userConfig;
        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");

        // Create and stage the initial file.
        fileSystem.touch("a.txt");
        fileSystem.echo("line 1", "a.txt", false);
        fileSystem.echo("line 2", "a.txt", true);

        repository.addFileToStaging(
            "a.txt",
            fileSystem.cat("a.txt")
        );

        repository.createCommit("initial commit", userConfig);

        // Modify the working directory file.
        fileSystem.echo("line 1 modified", "a.txt", false);
        fileSystem.echo("line 3", "a.txt", true);

        std::vector<std::string> expected;
        expected.push_back("Line 1:");
        expected.push_back("- line 1");
        expected.push_back("+ line 1 modified");
        expected.push_back("Line 2:");
        expected.push_back("- line 2");
        expected.push_back("+ line 3");

        assertEqual(
            repository.diffFile("a.txt", fileSystem),
            expected,
            "Modified file diff"
        );

        // Stage the modified content.
        repository.addFileToStaging(
            "a.txt",
            fileSystem.cat("a.txt")
        );

        // No difference should remain.
        assertEqual(
            repository.diffFile("a.txt", fileSystem),
            std::vector<std::string>(),
            "Unchanged staged file diff"
        );

        // Missing file should throw an exception.
        bool missingFileError = false;

        try {
            repository.diffFile("missing.txt", fileSystem);
        }
        catch (const std::exception&) {
            missingFileError = true;
        }

        if (!missingFileError) {
            throw std::runtime_error(
                "Missing file test failed."
            );
        }

        // Untracked file should throw an exception.
        fileSystem.touch("untracked.txt");

        bool untrackedFileError = false;

        try {
            repository.diffFile("untracked.txt", fileSystem);
        }
        catch (const std::exception&) {
            untrackedFileError = true;
        }

        if (!untrackedFileError) {
            throw std::runtime_error(
                "Untracked file test failed."
            );
        }

        std::cout << "All Repository diff tests passed."
                  << std::endl;

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "TEST FAILED: "
                  << error.what()
                  << std::endl;

        return 1;
    }
}
