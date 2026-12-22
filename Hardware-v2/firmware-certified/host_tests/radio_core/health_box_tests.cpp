// uses-cert: stamp-file GOLD 5D6E-4815-8A92-AE95
/// @file
/// Host tests of the published health of the radio.

#include <gtest/gtest.h>

#include "radio/health_box.hpp"

namespace {

/// A store that the box must keep showing.
constexpr radio::StoreReport kValidStore{.state = radio::StoreState::Valid};

/// A failed outcome with this reason.
// uses-cert: stamp GOLD EBBC-38A4-8085-E757
radio::RadioStatus failure(radio::RadioError error)
{
    return std::unexpected(error);
}

/// The health after publishing a powered radio.
// uses-cert: stamp GOLD 6077-8E7C-EB71-7596
radio::RadioHealth published(radio::HealthBox& box)
{
    box.publish({.analog = radio::AnalogSupply::On});
    return box.health();
}

}  // namespace

/// Before any command only the store is known.
// uses-cert: stamp GOLD F0DD-02D8-294F-E000
TEST(HealthBox, StartsWithTheStoreOnly)
{
    const radio::HealthBox box{kValidStore};
    const radio::RadioHealth health = box.health();
    EXPECT_EQ(health.analog, radio::AnalogSupply::Off);
    ASSERT_TRUE(health.store.has_value());
    EXPECT_EQ(health.store->state, radio::StoreState::Valid);
}

/// A failure stays until a command succeeds.
// uses-cert: stamp GOLD C7D1-8682-A976-1536
TEST(HealthBox, KeepsTheLastFailureUntilASuccess)
{
    radio::HealthBox box{kValidStore};
    box.record(failure(radio::RadioError::Timeout));
    EXPECT_EQ(published(box).lastError, radio::RadioError::Timeout);
    box.record({});
    EXPECT_FALSE(published(box).lastError.has_value());
}

/// A refresh reports failures and never clears one.
// uses-cert: stamp GOLD AD30-2C9B-C6DB-550D
TEST(HealthBox, NotingASuccessKeepsTheFailure)
{
    radio::HealthBox box{kValidStore};
    box.noteFailure(failure(radio::RadioError::Bus));
    box.noteFailure({});
    EXPECT_EQ(published(box).lastError, radio::RadioError::Bus);
}

/// The analog side being off is a state, not a failure.
// uses-cert: stamp GOLD B05D-844C-5F60-E473
TEST(HealthBox, AnalogOffClearsTheFailure)
{
    radio::HealthBox box{kValidStore};
    box.record(failure(radio::RadioError::Bus));
    box.record(failure(radio::RadioError::AnalogOff));
    EXPECT_FALSE(published(box).lastError.has_value());
}
