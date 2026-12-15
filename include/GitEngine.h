#ifndef GIT_ENGINE_H
#define GIT_ENGINE_H

#include <string>
#include <vector>

class FileSystem;
class Repository;
class UserConfig;

class GitEngine {
private:
    FileSystem& fileSystem;
    UserConfig& userConfig;
    Repository* repository;

    void ensureRepository() const;
    std::string resolveAbsolutePath(const std::string& path) const;
    std::string toRepositoryRelativePath(
        const std::string& absolutePath
    ) const;
    bool isPathInsideDirectory(
        const std::string& filePath,
        const std::string& directoryPath
    ) const;

public:
    GitEngine(FileSystem& fileSystem, UserConfig& userConfig);
    ~GitEngine();

    GitEngine(const GitEngine&) = delete;
    GitEngine& operator=(const GitEngine&) = delete;

    bool isInitialized() const;
    bool isDetachedHead() const;

    void init();
    void add(const std::string& path);
    int commit(const std::string& message);
    void reset(const std::string& path);
    const std::string& getCurrentBranchName() const;
    std::vector<std::string> listBranches() const;
    void createBranch(const std::string& branchName);
    void deleteBranch(const std::string& branchName);
    std::string checkout(const std::string& target);
    std::vector<std::string> diff(const std::string& fileName) const;
    std::vector<std::string> merge(const std::string& branchName);

    std::vector<std::string> status() const;
    std::vector<std::string> log() const;
};

#endif
