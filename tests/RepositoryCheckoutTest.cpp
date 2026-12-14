
#include "FileSystem.h"
#include "Repository.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>

int main() {
    try {
        FileSystem fileSystem;

        fileSystem.mkdir("project");
        fileSystem.cd("project");

        Repository repository(fileSystem.pwd());

        UserConfig userConfig;
        userConfig.setUserName("Mohammad");
        userConfig.setUserEmail("mohammad@example.com");

        // Create the first file and commit it on main.
        fileSystem.touch("a.txt");
        fileSystem.echo("version 1", "a.txt", false);

        repository.addFileToStaging(
            "a.txt",
            fileSystem.cat("a.txt")
        );

        repository.createCommit("first commit", userConfig);

        // Create feature branch and switch to it.
        repository.createBranch("feature");
        repository.checkoutBranch("feature", fileSystem);

        // Modify a.txt and commit the change on feature.
        fileSystem.echo("version 2", "a.txt", false);

        repository.addFileToStaging(
            "a.txt",
            fileSystem.cat("a.txt")
        );

        repository.createCommit("update a.txt", userConfig);

        // Create b.txt and commit it on feature.
        fileSystem.touch("b.txt");
        fileSystem.echo("new file", "b.txt", false);

        repository.addFileToStaging(
            "b.txt",
            fileSystem.cat("b.txt")
        );

        repository.createCommit("add b.txt", userConfig);

        // Checkout main.
        repository.checkoutBranch("main", fileSystem);

        if (fileSystem.cat("a.txt").size() != 1 ||
            fileSystem.cat("a.txt")[0] != "version 1") {
            throw std::runtime_error(
                "Checkout main did not restore a.txt."
            );
        }

        if (fileSystem.fileExistsByAbsolutePath("/project/b.txt")) {
            throw std::runtime_error(
                "Checkout main did not remove b.txt."
            );
        }

        // Checkout feature again.
        repository.checkoutBranch("feature", fileSystem);

        if (fileSystem.cat("a.txt").size() != 1 ||
            fileSystem.cat("a.txt")[0] != "version 2") {
            throw std::runtime_error(
                "Checkout feature did not restore a.txt."
            );
        }

        if (!fileSystem.fileExistsByAbsolutePath("/project/b.txt")) {
            throw std::runtime_error(
                "Checkout feature did not restore b.txt."
            );
        }

        if (fileSystem.cat("b.txt").size() != 1 ||
            fileSystem.cat("b.txt")[0] != "new file") {
            throw std::runtime_error(
                "Checkout feature restored incorrect b.txt content."
            );
        }

        std::cout << "All Repository checkout tests passed."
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
