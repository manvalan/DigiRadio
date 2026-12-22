// uses-cert: stamp-file GOLD 24B1-C1B1-C2CC-EDFA
/// @file
/// No source asks the filesystem to format when a mount fails, and only the
/// volume adapter may call a format of the library.

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

namespace {

/// The whole text of the file.
// uses-cert: stamp GOLD 00D9-0CDB-D9D2-F95D
std::string textOf(const std::filesystem::path& path)
{
    std::ifstream file(path);
    std::ostringstream all;
    all << file.rdbuf();
    return all.str();
}

/// Expects the file to hold no format that a person did not ask for.
// uses-cert: stamp GOLD 9453-CFD9-9761-17D0
void expectNoSilentFormat(const std::filesystem::path& path)
{
    const std::string text = textOf(path);
    EXPECT_EQ(text.find("format_if_mount_failed = true"), std::string::npos)
        << path;
    if (path.filename() != "littlefs_volume.cpp") {
        EXPECT_EQ(text.find("esp_littlefs_format"), std::string::npos)
            << path;
    }
}

// uses-cert: stamp GOLD 1727-885E-671B-8A9A
TEST(NoFormatOnMount, HoldsForEverySourceOfTheComponents)
{
    int seen = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             DIGIRADIO_COMPONENTS_DIR)) {
        if (entry.is_regular_file()) {
            expectNoSilentFormat(entry.path());
            ++seen;
        }
    }
    EXPECT_GT(seen, 0);
}

}  // namespace
