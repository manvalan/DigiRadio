// uses-cert: stamp-file GOLD C18A-107C-02F3-0D07
/// @file
/// Characterization of the bytes the release sends to the Si4684: the
/// code of the trial image must leave them as they are.

#include <cstdint>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "core/crc32.hpp"
#include "radio/dab_command.hpp"
#include "radio/dab_constants.hpp"
#include "radio/post_boot_plan.hpp"
#include "radio/si_command.hpp"
#include "crystal_command_values.hpp"
#include "release_bytes_test_constants.hpp"

namespace {

/// The bytes of the commands, one after the other.
// uses-cert: stamp GOLD 7F1B-931A-C46C-8B16
class SentBytes {
public:
    /// Adds the bytes of one command.
    // uses-cert: stamp GOLD 1A78-532C-D3D3-E09F
    void add(const radio::SiCommand& command)
    {
        const auto bytes = command.bytes();
        all_.insert(all_.end(), bytes.begin(), bytes.end());
    }

    /// CRC-32 of everything added.
    // uses-cert: stamp GOLD 4565-3006-7664-6BB4
    [[nodiscard]] std::uint32_t digest() const
    {
        return core::crc32(std::span<const std::uint8_t>(all_));
    }

private:
    std::vector<std::uint8_t> all_;
};

/// CRC-32 of the SET_PROPERTY commands of the plan of a band.
// uses-cert: stamp GOLD 93F6-6251-212C-B3EB
std::uint32_t planDigest(radio::Band band)
{
    SentBytes sent;
    for (const radio::Property& property :
         radio::PostBootPlan::forBand(band)) {
        sent.add(radio::setProperty(property));
    }
    return sent.digest();
}

}  // namespace

/// POWER_UP keeps the bytes of the release.
// uses-cert: stamp GOLD DD0F-698E-BE45-3451
TEST(ReleaseBytes, PowerUpIsUnchanged)
{
    SentBytes sent;
    sent.add(radio::powerUp(radio_test::kCommandParams));
    EXPECT_EQ(sent.digest(), release_bytes::kPowerUpDigest);
}

/// The FM and DAB plans after BOOT keep the bytes of the release.
// uses-cert: stamp GOLD B7D2-E792-25D2-CBB2
TEST(ReleaseBytes, PostBootPlansAreUnchanged)
{
    EXPECT_EQ(planDigest(radio::Band::Fm), release_bytes::kFmPlanDigest);
    EXPECT_EQ(planDigest(radio::Band::Dab), release_bytes::kDabPlanDigest);
}

/// DAB_TUNE_FREQ keeps the bytes of the release on every channel.
// uses-cert: stamp GOLD 3986-242F-7296-ADE0
TEST(ReleaseBytes, DabTuneIsUnchanged)
{
    SentBytes sent;
    for (std::size_t index = 0; index < radio::kDabChannelCount;
         ++index) {
        const auto channel = radio::DabChannel::fromIndex(index);
        ASSERT_TRUE(channel.has_value());
        sent.add(radio::dabTuneFreq(*channel));
    }
    EXPECT_EQ(sent.digest(), release_bytes::kDabTuneDigest);
}
