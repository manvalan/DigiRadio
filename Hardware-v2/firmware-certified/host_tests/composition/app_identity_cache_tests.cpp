// uses-cert: stamp-file GOLD 0645-FB20-E87D-6845
/// @file
/// Host tests of the identity cache that the health card reads.

#include <optional>

#include <gtest/gtest.h>

#include "composition/app_identity_cache.hpp"

namespace {

/// The image every test starts from.
// uses-cert: stamp GOLD 60CE-D5CF-0154-880E
boot::ImageIdentity testImage()
{
    return boot::ImageIdentity{.version = "test-version",
                               .elfSha = std::nullopt};
}

/// An identifier with every byte set, never blank.
// uses-cert: stamp GOLD 05DA-0D97-D575-680F
boot::Eui64 filledEui()
{
    boot::Eui64 eui{};
    eui.fill(1);
    return eui;
}

}  // namespace

// uses-cert: stamp GOLD 1006-913D-4C16-8795
TEST(AppIdentityCache, StartsWithTheImageAndNoIdentifier)
{
    const composition::AppIdentityCache cache{testImage()};
    const boot::AppIdentity identity = cache.identity();
    EXPECT_EQ(identity.image.version, "test-version");
    EXPECT_FALSE(identity.eui64.has_value());
}

// uses-cert: stamp GOLD 8938-5ED2-04C3-2A9D
TEST(AppIdentityCache, GivesBackTheRecordedIdentifier)
{
    composition::AppIdentityCache cache{testImage()};
    cache.recordEui64(filledEui());
    EXPECT_EQ(cache.identity().eui64, std::optional<boot::Eui64>{filledEui()});
}

// uses-cert: stamp GOLD 1520-0650-743E-9FA3
TEST(AppIdentityCache, AnEmptyReadingLeavesTheIdentifierEmpty)
{
    composition::AppIdentityCache cache{testImage()};
    cache.recordEui64(filledEui());
    cache.recordEui64(std::nullopt);
    EXPECT_FALSE(cache.identity().eui64.has_value());
}

// uses-cert: stamp GOLD F5AE-28FC-EAB3-023E
TEST(AppIdentityCache, ChipsStayNotVerified)
{
    const composition::AppIdentityCache cache{testImage()};
    const boot::ChipStates chips = cache.identity().chips;
    EXPECT_EQ(chips.si4684, boot::ChipState::NotVerified);
    EXPECT_EQ(chips.adau1452, boot::ChipState::NotVerified);
    EXPECT_EQ(chips.bt1058, boot::ChipState::NotVerified);
}
