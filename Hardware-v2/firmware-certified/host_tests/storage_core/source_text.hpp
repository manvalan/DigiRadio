// uses-cert: stamp-file GOLD 0079-455C-EE54-D5BF
/// @file
/// Reads a source file, for the tests that look at the sources.
#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace storage_test {

/// The whole text of the file.
// uses-cert: stamp GOLD 32D9-7ADC-9D0E-1EA0
inline std::string textOf(const std::filesystem::path& path)
{
    std::ifstream file(path);
    std::ostringstream all;
    all << file.rdbuf();
    return all.str();
}

}  // namespace storage_test
