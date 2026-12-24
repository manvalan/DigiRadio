// uses-cert: stamp-file GOLD C024-CAB0-EC3C-754C
/// @file
/// Host tests of the identity cache that the health card reads.

#include <optional>

#include <gtest/gtest.h>

#include "composition/app_identity_cache.hpp"

namespace {

/// The image every test starts from.
// uses-cert: stamp GOLD 1DCE-A05C-2976-6135
boot::ImageIdentity testImage()
{
    return boot::ImageIdentity{.version = "test-version",
                               .elfSha = std::nullopt};
}

/// An identifier with every byte set, never blank.
// uses-cert: stamp GOLD 0A8B-72B1-37ED-D329
boot::Eui64 filledEui()
{
    boot::Eui64 eui{};
    eui.fill(1);
    return eui;
}

}  // namespace

// uses-cert: stamp GOLD 4E7D-99B5-832B-CA87
TEST(AppIdentityCache, StartsWithTheImageAndNoIdentifier)
{
    const composition::AppIdentityCache cache{testImage()};
    const boot::AppIdentity identity = cache.identity();
    EXPECT_EQ(identity.image.version, "test-version");
    EXPECT_FALSE(identity.eui64.has_value());
}

// uses-cert: stamp GOLD BC61-C2E9-1D5E-B334
TEST(AppIdentityCache, GivesBackTheRecordedIdentifier)
{
    composition::AppIdentityCache cache{testImage()};
    cache.recordEui64(filledEui());
    EXPECT_EQ(cache.identity().eui64, std::optional<boot::Eui64>{filledEui()});
}

// uses-cert: stamp GOLD E084-1776-5961-AED5
TEST(AppIdentityCache, AnEmptyReadingLeavesTheIdentifierEmpty)
{
    composition::AppIdentityCache cache{testImage()};
    cache.recordEui64(filledEui());
    cache.recordEui64(std::nullopt);
    EXPECT_FALSE(cache.identity().eui64.has_value());
}

// uses-cert: stamp GOLD 8DCE-99AE-D656-7138
TEST(AppIdentityCache, ChipsStayNotVerified)
{
    const composition::AppIdentityCache cache{testImage()};
    const boot::ChipStates chips = cache.identity().chips;
    EXPECT_EQ(chips.si4684, boot::ChipState::NotVerified);
    EXPECT_EQ(chips.adau1452, boot::ChipState::NotVerified);
    EXPECT_EQ(chips.bt1058, boot::ChipState::NotVerified);
}
