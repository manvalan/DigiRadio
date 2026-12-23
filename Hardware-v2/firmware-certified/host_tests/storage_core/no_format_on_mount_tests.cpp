// uses-cert: stamp-file GOLD 2945-98D0-1D99-95B0
/// @file
/// No source asks the filesystem to format when a mount fails, and only the
/// volume adapter may call a format of the library.

#include <filesystem>
#include <string>

#include <gtest/gtest.h>

#include "source_text.hpp"

namespace {

using storage_test::textOf;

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
