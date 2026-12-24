// uses-cert: stamp-file GOLD 2402-11D9-68FA-340E
/// @file
/// Host tests of the published health of the radio.

#include <gtest/gtest.h>

#include "radio/health_box.hpp"

namespace {

/// A store that the box must keep showing.
constexpr radio::StoreReport kValidStore{.state = radio::StoreState::Valid};

/// The internal copy with that store, chosen by priority.
constexpr radio::ImagesReport kInternalImages{
    radio::SourceChoice::internal(radio::FallbackReason::Priority),
    kValidStore};

/// The copy on U3 with an empty store.
constexpr radio::ImagesReport kU3Images{radio::SourceChoice::u3(), {}};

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
// uses-cert: stamp GOLD 09F7-E055-E0A6-8F5B
TEST(HealthBox, StartsWithTheStoreOnly)
{
    const radio::HealthBox box{kInternalImages};
    const radio::RadioHealth health = box.health();
    EXPECT_EQ(health.analog, radio::AnalogSupply::Off);
    ASSERT_TRUE(health.images.has_value());
    EXPECT_EQ(health.images->store.state, radio::StoreState::Valid);
    EXPECT_EQ(health.images->source, kInternalImages.source);
}

/// A new choice of the images is published with the next health.
// uses-cert: stamp GOLD 43AC-365C-2B23-2828
TEST(HealthBox, PublishesTheChosenCopy)
{
    radio::HealthBox box{kInternalImages};
    box.noteImages(kU3Images);
    const radio::RadioHealth health = published(box);
    ASSERT_TRUE(health.images.has_value());
    EXPECT_EQ(health.images->source, radio::SourceChoice::u3());
    EXPECT_EQ(health.images->store.state, radio::StoreState::Absent);
    EXPECT_EQ(box.storeReport().state, radio::StoreState::Absent);
}

/// A failure stays until a command succeeds.
// uses-cert: stamp GOLD 7AA3-E397-B639-6409
TEST(HealthBox, KeepsTheLastFailureUntilASuccess)
{
    radio::HealthBox box{kInternalImages};
    box.record(failure(radio::RadioError::Timeout));
    EXPECT_EQ(published(box).lastError, radio::RadioError::Timeout);
    box.record({});
    EXPECT_FALSE(published(box).lastError.has_value());
}

/// A refresh reports failures and never clears one.
// uses-cert: stamp GOLD 4694-72BD-2FD8-A930
TEST(HealthBox, NotingASuccessKeepsTheFailure)
{
    radio::HealthBox box{kInternalImages};
    box.noteFailure(failure(radio::RadioError::Bus));
    box.noteFailure({});
    EXPECT_EQ(published(box).lastError, radio::RadioError::Bus);
}

/// The analog side being off is a state, not a failure.
// uses-cert: stamp GOLD C4C4-F89A-C4B8-EAB3
TEST(HealthBox, AnalogOffClearsTheFailure)
{
    radio::HealthBox box{kInternalImages};
    box.record(failure(radio::RadioError::Bus));
    box.record(failure(radio::RadioError::AnalogOff));
    EXPECT_FALSE(published(box).lastError.has_value());
}
