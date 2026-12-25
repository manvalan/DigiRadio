// uses-cert: stamp-file GOLD 10A2-6A85-F38B-408E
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
// uses-cert: stamp GOLD 10CA-B5DA-60E6-480D
bool adaptsTheLibrary(const std::filesystem::path& path)
{
    return path.filename() == "littlefs_volume.cpp" ||
           path.filename() == "idf_littlefs_blockdev_api.cpp";
}

/// Expects the file to hold no format that a person did not ask for.
// uses-cert: stamp GOLD C222-E260-49D9-6287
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

/// Looks at every file under the root and says how many it saw.
// uses-cert: stamp GOLD 43CF-936E-B23D-5DEA
int expectNoSilentFormatUnder(const char* root)
{
    int seen = 0;
    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(root)) {
        if (entry.is_regular_file()) {
            expectNoSilentFormat(entry.path());
            ++seen;
        }
    }
    return seen;
}

// uses-cert: stamp GOLD 3211-1B16-B130-8077
TEST(NoFormatOnMount, HoldsForEverySourceOfTheComponents)
{
    EXPECT_GT(expectNoSilentFormatUnder(DIGIRADIO_COMPONENTS_DIR), 0);
}

// uses-cert: stamp GOLD 90D5-D32F-E2EF-57BA
TEST(NoFormatOnMount, HoldsForTheCompositionOfMain)
{
    EXPECT_GT(expectNoSilentFormatUnder(DIGIRADIO_MAIN_DIR), 0);
}

}  // namespace
