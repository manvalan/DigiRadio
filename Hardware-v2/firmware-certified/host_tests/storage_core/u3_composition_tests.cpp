// uses-cert: stamp-file GOLD 69D4-34D5-B414-4CA4
/// @file
/// U3 looked at in the sources: nothing composed opens SPI3 or attaches
/// esp_flash, and only the recovery, the reader and the transport by hand
/// clock a byte out to U3.

#include <algorithm>
#include <array>
#include <filesystem>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "source_text.hpp"

namespace {

using storage_test::textOf;

/// What main/ would have to name to reach U3 through SPI3.
constexpr auto kSpi3Names = std::to_array<std::string_view>(
    {"SpiHostId::ExtFlash", "SPI3_HOST", "U3BootLook", "IdfU3Pads",
     "ExternalFlashAttach", "IdfEspFlashApi", "EspFlashIdentity"});

/// The sources that may clock a byte out to U3, and the port they use:
/// the recovery and the look of the boot, and the one transport after it.
constexpr auto kByteSenders = std::to_array<std::string_view>(
    {"u3_bit_bang.hpp", "idf_u3_bit_bang.hpp", "idf_u3_bit_bang.cpp",
     "u3_recovery.cpp", "u3_reader.cpp", "bit_bang_flash_io.cpp"});

/// Expects none of the names of SPI3 in the file.
// uses-cert: stamp GOLD FD34-45D1-4A17-0265
void expectNoSpi3(const std::filesystem::path& path)
{
    const std::string text = textOf(path);
    for (const std::string_view name : kSpi3Names) {
        EXPECT_EQ(text.find(name), std::string::npos) << path << " " << name;
    }
}

/// Expects no byte clocked out by the file, unless it is one of the few.
// uses-cert: stamp GOLD 2133-4459-E757-7E1E
void expectNoByteSent(const std::filesystem::path& path)
{
    if (std::ranges::contains(kByteSenders, path.filename().string())) {
        return;
    }
    EXPECT_EQ(textOf(path).find("clockOut("), std::string::npos) << path;
}

// uses-cert: stamp GOLD 9C88-A9AD-B8BD-E66F
TEST(U3Composition, MainNeverReachesSpi3)
{
    int seen = 0;
    for (const auto& entry :
         std::filesystem::directory_iterator(DIGIRADIO_MAIN_DIR)) {
        expectNoSpi3(entry.path());
        ++seen;
    }
    EXPECT_GT(seen, 0);
}

// uses-cert: stamp GOLD 174F-15BB-A9EE-EBA5
TEST(U3Composition, TheWatchRereadsThroughTheTransportByHand)
{
    const std::string wiring = textOf(
        std::filesystem::path{DIGIRADIO_MAIN_DIR} / "u3_wiring.hpp");
    EXPECT_NE(wiring.find("storage::U3BitBangReader reader{pins};"),
              std::string::npos);
    EXPECT_NE(wiring.find("storage::FlashIoIdentity identity{transport.io};"),
              std::string::npos);
    EXPECT_NE(wiring.find("diag::U3Watch watch{check, identity};"),
              std::string::npos);
}

// uses-cert: stamp GOLD F6B1-D4C0-7823-EFC2
TEST(U3Composition, OnlyRecoveryAndReaderSendBytes)
{
    for (const auto& root : {DIGIRADIO_COMPONENTS_DIR, DIGIRADIO_MAIN_DIR}) {
        for (const auto& entry :
             std::filesystem::recursive_directory_iterator(root)) {
            if (entry.is_regular_file()) {
                expectNoByteSent(entry.path());
            }
        }
    }
}

}  // namespace
