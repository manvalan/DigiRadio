/// @file
/// No source outside the boot look may build a raw driver of U3: after the
/// hand-over esp_flash is the only owner of its chip select.

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

namespace {

/// The sources that may name the raw driver: itself, and the boot look
/// with what it is made of.
constexpr std::array<std::string_view, 7> kRawDriverSources{
    "spi_nor_flash.hpp", "spi_nor_flash.cpp", "flash_bring_up.hpp",
    "flash_bring_up.cpp", "u3_prober.hpp", "u3_prober.cpp",
    "u3_boot_look.cpp"};

/// The whole text of the file.
std::string textOf(const std::filesystem::path& path)
{
    std::ifstream file(path);
    std::ostringstream all;
    all << file.rdbuf();
    return all.str();
}

/// Expects no raw driver in the file, unless it is one of the few.
void expectNoRawDriver(const std::filesystem::path& path)
{
    if (std::ranges::contains(kRawDriverSources,
                              path.filename().string())) {
        return;
    }
    EXPECT_EQ(textOf(path).find("SpiNorFlash"), std::string::npos) << path;
}

TEST(U3SingleOwner, OnlyTheBootLookDrivesU3Raw)
{
    int seen = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             DIGIRADIO_COMPONENTS_DIR)) {
        if (entry.is_regular_file()) {
            expectNoRawDriver(entry.path());
            ++seen;
        }
    }
    EXPECT_GT(seen, 0);
}

}  // namespace
