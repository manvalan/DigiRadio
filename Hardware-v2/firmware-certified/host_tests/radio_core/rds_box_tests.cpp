// uses-cert: stamp-file GOLD 3873-333D-5253-CB87
/// @file
/// Host tests of the published RDS, also across tasks.

#include <gtest/gtest.h>

#include <thread>

#include "radio/rds_box.hpp"
#include "radio/rds_decoder.hpp"
#include "rds_station.hpp"

namespace {

/// A snapshot with a name, as the decoder makes it.
// uses-cert: stamp GOLD 711A-A04B-99B0-ABF9
radio::RdsSnapshot named(std::string_view name)
{
    radio::RdsDecoder decoder;
    for (std::size_t i = 0; i < radio_test::kNameGroups; ++i) {
        decoder.apply(
            radio_test::psGroup(name, i % radio_test::kPsSegmentCount),
            core::Instant<core::ms>{core::Delay<core::ms>{0}});
    }
    return decoder.snapshot();
}

/// Whether the box holds nothing or the name.
// uses-cert: stamp GOLD EE5A-02A9-086C-646D
bool isWhole(const radio::RdsBox& box)
{
    const auto name = box.snapshot().name;
    return !name || name->view() == "RADIO101";
}

}  // namespace

/// Empty until something is published.
// uses-cert: stamp GOLD F495-0689-0C75-507F
TEST(RdsBox, HoldsThePublished)
{
    radio::RdsBox box;
    EXPECT_FALSE(box.snapshot().name.has_value());
    box.publish(named("RADIO101"));
    ASSERT_TRUE(box.snapshot().name.has_value());
    EXPECT_EQ(box.snapshot().name->view(), "RADIO101");
}

/// A reader never sees half a picture.
// uses-cert: stamp GOLD 91D2-1847-4D52-9A70
TEST(RdsBox, ReadersSeeWholeSnapshots)
{
    radio::RdsBox box;
    const radio::RdsSnapshot full = named("RADIO101");
    std::thread writer([&] {
        for (std::size_t i = 0; i < radio_test::kPublications; ++i) {
            box.publish(i % 2 == 0 ? full : radio::RdsSnapshot{});
        }
    });
    for (std::size_t i = 0; i < radio_test::kPublications; ++i) {
        EXPECT_TRUE(isWhole(box));
    }
    writer.join();
}

/// The clock is offered only the trusted time.
// uses-cert: stamp GOLD 3AF8-C31A-8E4E-D1C8
TEST(RdsBox, OffersTheTrustedTimeOnly)
{
    radio::RdsBox box;
    radio::RdsSnapshot snapshot{};
    const radio::FmTimeReading reading{
        radio::UtcTime{core::Delay<core::s>{1}},
        core::Instant<core::ms>{core::Delay<core::ms>{1}}};
    snapshot.clock.latest = reading;
    box.publish(snapshot);
    const radio::IFmTimeSource& source = box;
    EXPECT_FALSE(source.latestTime().has_value());
    snapshot.clock.trusted = reading;
    box.publish(snapshot);
    EXPECT_EQ(source.latestTime(), reading);
}
