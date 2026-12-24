// uses-cert: stamp-file GOLD 02CE-D9E3-5CC2-CB82
/// @file
/// No source asks the filesystem to format when a mount fails, and only the
/// adapters of the library under the volume may call its format.

#include <filesystem>
#include <string>

#include <gtest/gtest.h>

#include "source_text.hpp"

namespace {

using storage_test::textOf;

/// The two adapters of the library under LittleFsVolume, on a partition
/// and on the block device of U3: only they may name its format.
// uses-cert: stamp GOLD 2B11-D4E5-74C3-372A
bool adaptsTheLibrary(const std::filesystem::path& path)
{
    return path.filename() == "littlefs_volume.cpp" ||
           path.filename() == "idf_littlefs_blockdev_api.cpp";
}

/// Expects the file to hold no format that a person did not ask for.
// uses-cert: stamp GOLD AA65-18FA-D7E0-CA6D
void expectNoSilentFormat(const std::filesystem::path& path)
{
    const std::string text = textOf(path);
    EXPECT_EQ(text.find("format_if_mount_failed = true"), std::string::npos)
        << path;
    if (!adaptsTheLibrary(path)) {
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
