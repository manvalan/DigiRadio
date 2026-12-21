// uses-cert: stamp-file GOLD B55C-D923-67D1-3CE5
/// @file
/// The BLE status answer must fit one attribute also in its worst case.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "boot/health_render.hpp"
#include "fake_radio_health_source.hpp"
#include "firmware_constants.hpp"
#include "health_test_constants.hpp"
#include "radio_health/health_with_radio.hpp"

namespace {

constexpr auto kByteMax = std::numeric_limits<std::uint8_t>::max();
constexpr auto kWordMax = std::numeric_limits<std::uint32_t>::max();
constexpr auto kSignedMin = std::numeric_limits<std::int8_t>::min();

/// The link and roaming with the longest text the card can write.
// uses-cert: stamp GOLD 150F-DA3A-5010-A3C8
boot::RadioHealth longestLink()
{
    boot::Bssid address{};
    address.fill(kByteMax);
    return boot::RadioHealth{
        boot::LinkInfo{kSignedMin, address, kByteMax},
        boot::RoamStats{kWordMax, boot::BootError::ScanFailed},
        boot::BleStatus::TransportFailed};
}

/// A board whose every value is the longest the renderer can write.
// uses-cert: stamp GOLD FF30-D784-32BF-1C8A
class LongestBoard final : public boot::IHealthSource {
public:
    // uses-cert: stamp GOLD 6EC1-2902-7A56-33F2
    [[nodiscard]] boot::HealthReport report() const override
    {
        return boot::HealthReport{
            {kWordMax, false, false, true,
             boot::HistoryHealth::WriteFailed},
            boot::ResetKind::DeepSleep,
            std::nullopt,
            boot::HistoryError::WriteFailed,
            {kByteMax, boot::SlotContent::Production, false},
            false,
            longestLink()};
    }
};

/// Bytes of the BLE answer for this radio health.
// uses-cert: stamp GOLD F968-DCFF-BF67-BEB4
std::size_t answerBytes(const radio::RadioHealth& health)
{
    const LongestBoard board;
    radio_test::FakeRadioHealthSource radio;
    radio.value = health;
    const radio_health::HealthWithRadio source(
        board, radio, radio_health::RadioDetail::Brief);
    return boot::renderHealth(source.report(),
                              {firmware::kFirmwareName})
        .size();
}

/// The longest answer over every store state.
// uses-cert: stamp GOLD 902B-5391-8294-6EC8
std::size_t longestOverStores(radio::RadioHealth health)
{
    std::size_t longest = 0;
    for (const auto state :
         {radio::StoreState::Absent, radio::StoreState::Valid,
          radio::StoreState::CrcBad}) {
        health.store = radio::StoreReport{state, {}};
        longest = std::max(longest, answerBytes(health));
    }
    return longest;
}

/// The longest answer over every band, analog side on or off.
// uses-cert: stamp GOLD 8224-7642-1799-C1E4
std::size_t longestOverBands(radio::RadioHealth health)
{
    std::size_t longest = 0;
    for (const auto band : {radio::RadioBand::None, radio::RadioBand::Fm,
                            radio::RadioBand::Dab}) {
        health.chip.band = band;
        health.analog = true;
        longest = std::max(longest, longestOverStores(health));
        health.analog = false;
        longest = std::max(longest, longestOverStores(health));
    }
    return longest;
}

/// 512 bytes of attribute less the 16 of the AES-GCM tag: every error, band
/// and store state on the longest board stays within them.
// uses-cert: stamp GOLD 227B-CEEC-A9E5-B261
TEST(BleStatusSize, fitsOneAttributeInTheWorstCase)
{
    std::size_t longest = 0;
    for (const auto& [error, name] : radio_test::kErrorNames) {
        radio::RadioHealth health{};
        health.lastError = error;
        longest = std::max(longest, longestOverBands(health));
    }
    RecordProperty("longest_bytes", static_cast<int>(longest));
    EXPECT_LE(longest, radio_test::kBleStatusMaxBytes);
}

}  // namespace
