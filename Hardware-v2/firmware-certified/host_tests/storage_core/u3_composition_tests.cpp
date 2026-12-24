// uses-cert: stamp-file GOLD DED8-D23A-7390-F21B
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
// uses-cert: stamp GOLD 62A8-E70C-C77C-90AB
void expectNoSpi3(const std::filesystem::path& path)
{
    const std::string text = textOf(path);
    for (const std::string_view name : kSpi3Names) {
        EXPECT_EQ(text.find(name), std::string::npos) << path << " " << name;
    }
}

/// Expects no byte clocked out by the file, unless it is one of the few.
// uses-cert: stamp GOLD 138B-C748-13B3-A841
void expectNoByteSent(const std::filesystem::path& path)
{
    if (std::ranges::contains(kByteSenders, path.filename().string())) {
        return;
    }
    EXPECT_EQ(textOf(path).find("clockOut("), std::string::npos) << path;
}

// uses-cert: stamp GOLD 696E-1ECC-20AE-6C5D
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

// uses-cert: stamp GOLD 5BEE-EB27-27C7-E270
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

// uses-cert: stamp GOLD 9323-500C-2D8E-8B80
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
