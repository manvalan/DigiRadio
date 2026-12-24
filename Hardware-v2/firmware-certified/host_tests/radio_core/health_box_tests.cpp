// uses-cert: stamp-file GOLD F47A-0424-4986-F558
/// @file
/// Host tests of the published health of the radio.

#include <gtest/gtest.h>

#include "radio/health_box.hpp"

namespace {

/// A store that the box must keep showing.
constexpr radio::StoreReport kValidStore{.state = radio::StoreState::Valid};

/// A failed outcome with this reason.
// uses-cert: stamp GOLD A2F6-D748-599F-65EA
radio::RadioStatus failure(radio::RadioError error)
{
    return std::unexpected(error);
}

/// The health after publishing a powered radio.
// uses-cert: stamp GOLD F6D2-36EA-F7F9-D994
radio::RadioHealth published(radio::HealthBox& box)
{
    box.publish({.analog = radio::AnalogSupply::On});
    return box.health();
}

}  // namespace

/// Before any command only the store is known.
// uses-cert: stamp GOLD 8CC9-3454-895C-9868
TEST(HealthBox, StartsWithTheStoreOnly)
{
    const radio::HealthBox box{kValidStore};
    const radio::RadioHealth health = box.health();
    EXPECT_EQ(health.analog, radio::AnalogSupply::Off);
    ASSERT_TRUE(health.store.has_value());
    EXPECT_EQ(health.store->state, radio::StoreState::Valid);
}

/// A failure stays until a command succeeds.
// uses-cert: stamp GOLD FF39-8358-D2BD-843E
TEST(HealthBox, KeepsTheLastFailureUntilASuccess)
{
    radio::HealthBox box{kValidStore};
    box.record(failure(radio::RadioError::Timeout));
    EXPECT_EQ(published(box).lastError, radio::RadioError::Timeout);
    box.record({});
    EXPECT_FALSE(published(box).lastError.has_value());
}

/// A refresh reports failures and never clears one.
// uses-cert: stamp GOLD A7CF-69A1-4866-811F
TEST(HealthBox, NotingASuccessKeepsTheFailure)
{
    radio::HealthBox box{kValidStore};
    box.noteFailure(failure(radio::RadioError::Bus));
    box.noteFailure({});
    EXPECT_EQ(published(box).lastError, radio::RadioError::Bus);
}

/// The analog side being off is a state, not a failure.
// uses-cert: stamp GOLD 842C-EAA8-350A-79FE
TEST(HealthBox, AnalogOffClearsTheFailure)
{
    radio::HealthBox box{kValidStore};
    box.record(failure(radio::RadioError::Bus));
    box.record(failure(radio::RadioError::AnalogOff));
    EXPECT_FALSE(published(box).lastError.has_value());
}
