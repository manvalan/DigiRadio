// uses-cert: stamp-file GOLD 15D2-53C9-D1F0-4913
/// @file
/// Paths of the files of the volume.
#include "storage_shell/posix_paths.hpp"

#include "storage/fs_limits.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD E6A6-5ED6-8E42-97A9
std::string pathIn(const std::string& root, const storage::FileName& name)
{
    return root + '/' + name.text();
}

// uses-cert: stamp GOLD 839D-ECA9-78FB-BD3C
std::string tempPathIn(const std::string& root,
                       const storage::FileName& name)
{
    return pathIn(root, name) + std::string{storage::kTempSuffix};
}

}  // namespace storage_shell
