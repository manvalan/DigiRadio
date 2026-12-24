// uses-cert: stamp-file GOLD 168C-A62D-3E57-6494
/// @file
/// Where a file of the volume and its temporary file live under a root.
#pragma once

#include <string>

#include "storage/file_types.hpp"

namespace storage_shell {

/// Full path of the file under root.
[[nodiscard]] std::string pathIn(const std::string& root,
                                 const storage::FileName& name);

/// Full path of the temporary file of name under root.
[[nodiscard]] std::string tempPathIn(const std::string& root,
                                     const storage::FileName& name);

}  // namespace storage_shell
