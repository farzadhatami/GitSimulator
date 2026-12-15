#include "FileSystem.h"
#include "GitEngine.h"
#include "UserConfig.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool contains(
    const std::vector<std::string>& values,
    const std::string& expected
) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i] == expected) {
            return true;
        }
    }
    return false;
}

bool mergeFails(GitEngine& engine, const std::string& branchName) {
    try {
        engine.merge(branchName);
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

bool commitFails(GitEngine& engine) {
    try {
        engine.commit("feat(test): unresolved merge");
    } catch (const std::exception&) {
        return true;
    }
    return false;
}

void configure(UserConfig& user) {
    user.setUserName("Tester");
    user.setUserEmail("tester@example.com");
}

void initializeProject(
    FileSystem& fileSystem,
    GitEngine& engine,
    UserConfig& user,
    const std::string& directory
) {
    fileSystem.mkdir(directory);
    fileSystem.cd(directory);
    engine.init();
    configure(user);
}

} // namespace

int main() {
    try {
        // Fast-forward, already-up-to-date, and clean-tree precondition.
        {
            FileSystem fileSystem;
            UserConfig user;
            GitEngine engine(fileSystem, user);
            initializeProject(fileSystem, engine, user, "fast-forward");

            fileSystem.touch("base.txt");
            fileSystem.echo("base", "base.txt", false);
            engine.add("base.txt");
            engine.commit("feat(test): add base file");

            engine.createBranch("feature");
            engine.checkout("feature");
            fileSystem.touch("feature.txt");
            fileSystem.echo("feature", "feature.txt", false);
            engine.add("feature.txt");
            engine.commit("feat(test): add feature file");

            engine.checkout("main");
            std::vector<std::string> result = engine.merge("feature");
            require(result.size() == 1 && result[0] == "Fast-forward",
                    "GitEngine did not report fast-forward.");

            result = engine.merge("feature");
            require(result.size() == 1 &&
                    result[0] == "Already up to date",
                    "GitEngine did not report already-up-to-date.");

            fileSystem.echo("local edit", "base.txt", false);
            require(mergeFails(engine, "feature"),
                    "Merge accepted modified tracked files when already up to date.");
            engine.add("base.txt");
            require(mergeFails(engine, "feature"),
                    "Merge accepted staged changes when already up to date.");
        }

        // A clean three-way merge is completed automatically.
        {
            FileSystem fileSystem;
            UserConfig user;
            GitEngine engine(fileSystem, user);
            initializeProject(fileSystem, engine, user, "auto-merge");

            fileSystem.touch("base.txt");
            fileSystem.echo("base", "base.txt", false);
            engine.add("base.txt");
            engine.commit("feat(test): create common base");

            engine.createBranch("feature");
            engine.checkout("feature");
            fileSystem.touch("feature.txt");
            fileSystem.echo("feature", "feature.txt", false);
            engine.add("feature.txt");
            engine.commit("feat(test): add feature change");

            engine.checkout("main");
            fileSystem.touch("main.txt");
            fileSystem.echo("main", "main.txt", false);
            engine.add("main.txt");
            engine.commit("feat(test): add main change");

            std::vector<std::string> result = engine.merge("feature");
            require(result.size() == 1 && result[0] == "Merge completed.",
                    "GitEngine did not report successful three-way merge.");
            require(fileSystem.fileExistsByAbsolutePath("/auto-merge/main.txt") &&
                    fileSystem.fileExistsByAbsolutePath("/auto-merge/feature.txt"),
                    "Three-way merge did not preserve both branch changes.");
            require(contains(engine.log(),
                    "Message: Merge branch 'feature' into main"),
                    "Merge commit did not use the required default message.");
        }

        // Content conflicts remain unresolved until the user stages a resolution.
        {
            FileSystem fileSystem;
            UserConfig user;
            GitEngine engine(fileSystem, user);
            initializeProject(fileSystem, engine, user, "conflict");

            fileSystem.touch("shared.txt");
            fileSystem.echo("base", "shared.txt", false);
            engine.add("shared.txt");
            engine.commit("feat(test): add shared file");

            engine.createBranch("feature");
            engine.checkout("feature");
            fileSystem.echo("feature version", "shared.txt", false);
            engine.add("shared.txt");
            engine.commit("feat(test): change shared file on feature");

            engine.checkout("main");
            fileSystem.echo("main version", "shared.txt", false);
            engine.add("shared.txt");
            engine.commit("feat(test): change shared file on main");

            std::vector<std::string> result = engine.merge("feature");
            require(contains(result,
                    "CONFLICT (content): Merge conflict in shared.txt"),
                    "GitEngine did not report the content conflict.");
            require(contains(result,
                    "Automatic merge failed; fix conflicts and then commit the result."),
                    "GitEngine did not print the conflict-resolution instruction.");
            require(mergeFails(engine, "feature"),
                    "A second merge was allowed while conflict resolution was pending.");
            require(commitFails(engine),
                    "Commit was not prevented while conflicts remained.");

            fileSystem.echo("resolved version", "shared.txt", false);
            engine.add("shared.txt");
            engine.commit("fix(merge): resolve shared file conflict");

            require(!contains(engine.status(), "Merge in progress"),
                    "Merge state was not cleared after the resolution commit.");
        }

        // Detached HEAD and unknown branch are rejected.
        {
            FileSystem fileSystem;
            UserConfig user;
            GitEngine engine(fileSystem, user);
            initializeProject(fileSystem, engine, user, "invalid-merge");

            fileSystem.touch("base.txt");
            fileSystem.echo("base", "base.txt", false);
            engine.add("base.txt");
            engine.commit("feat(test): initial commit");
            engine.createBranch("feature");

            require(mergeFails(engine, "missing"),
                    "Merge accepted an unknown branch.");

            engine.checkout("1");
            require(mergeFails(engine, "feature"),
                    "Merge was allowed in detached HEAD state.");
        }

        std::cout << "All GitEngine merge tests passed." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILED: " << error.what() << std::endl;
        return 1;
    }
}
