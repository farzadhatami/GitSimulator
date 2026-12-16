
#include "FileSystem.h"
#include "Repository.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void stageFile(
    Repository& repository,
    FileSystem& fileSystem,
    const std::string& relativePath,
    const std::string& absolutePath
) {
    repository.addFileToStaging(
        relativePath,
        fileSystem.readFileByAbsolutePath(absolutePath)
    );
}

void createCommit(
    Repository& repository,
    UserConfig& userConfig,
    const std::string& message
) {
    repository.createCommit(message, userConfig);
}

// حفظ تست‌های قبلی Repository Checkout
void testBasicBranchCheckout() {
    FileSystem fileSystem;
    fileSystem.mkdir("project");
    fileSystem.cd("project");

    Repository repository(fileSystem.pwd());

    UserConfig userConfig;
    userConfig.setUserName("Mohammad");
    userConfig.setUserEmail("mohammad@example.com");

    fileSystem.touch("a.txt");
    fileSystem.echo("version 1", "a.txt", false);

    stageFile(repository, fileSystem, "a.txt", "/project/a.txt");
    createCommit(repository, userConfig, "first commit");

    repository.createBranch("feature");
    repository.checkoutBranch("feature", fileSystem);

    fileSystem.echo("version 2", "a.txt", false);

    stageFile(repository, fileSystem, "a.txt", "/project/a.txt");
    createCommit(repository, userConfig, "update a.txt");

    fileSystem.touch("b.txt");
    fileSystem.echo("new file", "b.txt", false);

    stageFile(repository, fileSystem, "b.txt", "/project/b.txt");
    createCommit(repository, userConfig, "add b.txt");

    repository.checkoutBranch("main", fileSystem);

    require(
        fileSystem.cat("a.txt").size() == 1 &&
        fileSystem.cat("a.txt")[0] == "version 1",
        "Checkout main did not restore a.txt."
    );

    require(
        !fileSystem.fileExistsByAbsolutePath("/project/b.txt"),
        "Checkout main did not remove b.txt."
    );

    repository.checkoutBranch("feature", fileSystem);

    require(
        fileSystem.cat("a.txt").size() == 1 &&
        fileSystem.cat("a.txt")[0] == "version 2",
        "Checkout feature did not restore a.txt."
    );

    require(
        fileSystem.fileExistsByAbsolutePath("/project/b.txt"),
        "Checkout feature did not restore b.txt."
    );

    require(
        fileSystem.cat("b.txt").size() == 1 &&
        fileSystem.cat("b.txt")[0] == "new file",
        "Checkout feature restored incorrect b.txt content."
    );
}

void testFileDirectoryTransitions() {
    FileSystem fileSystem;
    fileSystem.mkdir("project");
    fileSystem.cd("project");

    Repository repository(fileSystem.pwd());

    UserConfig userConfig;
    userConfig.setUserName("Mohammad");
    userConfig.setUserEmail("mohammad@example.com");

    fileSystem.touch("base.txt");
    fileSystem.echo("base", "base.txt", false);

    stageFile(repository, fileSystem, "base.txt", "/project/base.txt");
    createCommit(repository, userConfig, "initial commit");

    // ابتدا شاخه‌ای با فایل docs ایجاد می‌کنیم.
    repository.createBranch("file-version");
    repository.checkoutBranch("file-version", fileSystem);

    fileSystem.touch("docs");
    fileSystem.echo("docs is now a file", "docs", false);

    stageFile(repository, fileSystem, "docs", "/project/docs");
    createCommit(repository, userConfig, "add docs file");

    // شاخه دوم از main ساخته می‌شود و docs در آن پوشه است.
    repository.checkoutBranch("main", fileSystem);
    repository.createBranch("directory-version");
    repository.checkoutBranch("directory-version", fileSystem);

    fileSystem.mkdir("docs");
    fileSystem.cd("docs");

    fileSystem.touch("guide.txt");
    fileSystem.echo("guide content", "guide.txt", false);

    fileSystem.cd("..");

    stageFile(
        repository,
        fileSystem,
        "docs/guide.txt",
        "/project/docs/guide.txt"
    );

    createCommit(repository, userConfig, "add docs directory");

    // تبدیل پوشه به فایل
    repository.checkoutBranch("file-version", fileSystem);

    require(
        fileSystem.cat("docs").at(0) == "docs is now a file",
        "Directory-to-file checkout did not restore the target file."
    );

    // تبدیل فایل به پوشه
    repository.checkoutBranch("directory-version", fileSystem);
    fileSystem.cd("docs");

    require(
        fileSystem.cat("guide.txt").at(0) == "guide content",
        "File-to-directory checkout did not restore docs/guide.txt."
    );

    // Checkout نباید پوشه جاری را حذف کند.
    bool checkoutRejected = false;

    try {
        repository.checkoutBranch("file-version", fileSystem);
    } catch (const std::exception&) {
        checkoutRejected = true;
    }

    require(
        checkoutRejected,
        "Checkout should reject removing the current working directory."
    );

    require(
        fileSystem.pwd() == "/project/docs",
        "Failed checkout should preserve the current working directory."
    );

    require(
        fileSystem.cat("guide.txt").at(0) == "guide content",
        "Failed checkout modified a tracked file inside the current directory."
    );

    fileSystem.cd("..");
    repository.checkoutBranch("file-version", fileSystem);

    require(
        fileSystem.cat("docs").at(0) == "docs is now a file",
        "Checkout should succeed after leaving the directory."
    );

    // دوباره تبدیل فایل به پوشه
    repository.checkoutBranch("directory-version", fileSystem);
    fileSystem.cd("docs");

    require(
        fileSystem.cat("guide.txt").at(0) == "guide content",
        "Repeated file-to-directory checkout failed."
    );
}

void testUntrackedDirectoryPreservationAndCollision() {
    FileSystem fileSystem;
    fileSystem.mkdir("project");
    fileSystem.cd("project");

    Repository repository(fileSystem.pwd());

    UserConfig userConfig;
    userConfig.setUserName("Mohammad");
    userConfig.setUserEmail("mohammad@example.com");

    fileSystem.touch("base.txt");
    fileSystem.echo("base", "base.txt", false);

    stageFile(repository, fileSystem, "base.txt", "/project/base.txt");
    createCommit(repository, userConfig, "initial commit");

    repository.createBranch("with-docs-file");
    repository.checkoutBranch("with-docs-file", fileSystem);

    fileSystem.touch("docs");
    fileSystem.echo("tracked docs file", "docs", false);

    stageFile(repository, fileSystem, "docs", "/project/docs");
    createCommit(repository, userConfig, "add docs file");

    repository.checkoutBranch("main", fileSystem);

    // پوشه خالی Untracked بدون تعارض باید حفظ شود.
    fileSystem.mkdir("safe-folder");

    repository.checkoutBranch("with-docs-file", fileSystem);
    fileSystem.cd("safe-folder");

    require(
        fileSystem.ls().empty(),
        "Checkout should preserve a non-colliding empty untracked directory."
    );

    fileSystem.cd("..");
    repository.checkoutBranch("main", fileSystem);
    fileSystem.cd("safe-folder");

    require(
        fileSystem.ls().empty(),
        "Checkout back to main should preserve the untracked directory."
    );

    fileSystem.cd("..");

    // فایل Untracked داخل docs باید مانع جایگزینی docs با فایل شود.
    fileSystem.mkdir("docs");
    fileSystem.cd("docs");

    fileSystem.touch("extra.txt");
    fileSystem.echo("untracked content", "extra.txt", false);

    fileSystem.cd("..");

    bool fileCollisionRejected = false;

    try {
        repository.checkoutBranch("with-docs-file", fileSystem);
    } catch (const std::exception&) {
        fileCollisionRejected = true;
    }

    require(
        fileCollisionRejected,
        "Checkout should reject a target file that conflicts with an untracked directory."
    );

    fileSystem.cd("docs");

    require(
        fileSystem.cat("extra.txt").at(0) == "untracked content",
        "Failed checkout modified an untracked file."
    );

    fileSystem.rm("extra.txt");

    require(
        fileSystem.ls().empty(),
        "The test directory should now be empty."
    );

    fileSystem.cd("..");

    // حتی پوشه خالی Untracked هم نباید حذف یا جایگزین شود.
    bool emptyDirectoryCollisionRejected = false;

    try {
        repository.checkoutBranch("with-docs-file", fileSystem);
    } catch (const std::exception&) {
        emptyDirectoryCollisionRejected = true;
    }

    require(
        emptyDirectoryCollisionRejected,
        "Checkout should reject a target file that conflicts with an empty untracked directory."
    );

    fileSystem.cd("docs");

    require(
        fileSystem.ls().empty(),
        "Failed checkout should preserve the empty untracked directory."
    );
}

} // namespace

int main() {
    try {
        testBasicBranchCheckout();
        testFileDirectoryTransitions();
        testUntrackedDirectoryPreservationAndCollision();

        std::cout << "All Repository checkout tests passed."
                  << std::endl;
    } catch (const std::exception& exception) {
        std::cerr << "TEST FAILED: " << exception.what()
                  << std::endl;
        return 1;
    }

    return 0;
}
