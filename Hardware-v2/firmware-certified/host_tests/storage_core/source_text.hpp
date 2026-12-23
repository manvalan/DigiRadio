// uses-cert: stamp-file GOLD B51F-67D1-B1F2-DC1B
/// @file
/// Reads a source file, for the tests that look at the sources.
#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace storage_test {

/// The whole text of the file.
// uses-cert: stamp GOLD B26C-9196-0907-9CDE
inline std::string textOf(const std::filesystem::path& path)
{
    std::ifstream file(path);
    std::ostringstream all;
    all << file.rdbuf();
    return all.str();
}

}  // namespace storage_test
