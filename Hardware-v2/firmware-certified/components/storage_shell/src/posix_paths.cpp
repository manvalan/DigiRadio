// uses-cert: stamp-file GOLD 7244-7216-3799-22B6
/// @file
/// Paths of the files of the volume.
#include "storage_shell/posix_paths.hpp"

#include "storage/fs_limits.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 2535-5D74-9048-8F68
std::string pathIn(const std::string& root, const storage::FileName& name)
{
    return root + '/' + name.text();
}

// uses-cert: stamp GOLD 9431-4875-46B9-E2AA
std::string tempPathIn(const std::string& root,
                       const storage::FileName& name)
{
    return pathIn(root, name) + std::string{storage::kTempSuffix};
}

}  // namespace storage_shell
