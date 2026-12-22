// uses-cert: stamp-file GOLD 1680-4E50-4618-201D
/// @file
/// Host tests of the published RDS, also across tasks.

#include <gtest/gtest.h>

#include <thread>

#include "radio/rds_box.hpp"
#include "radio/rds_decoder.hpp"
#include "rds_station.hpp"

namespace {

/// A snapshot with a name, as the decoder makes it.
// uses-cert: stamp GOLD 32C6-FB44-C5DC-72D3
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
// uses-cert: stamp GOLD 4A61-23DE-B6F4-DB08
bool isWhole(const radio::RdsBox& box)
{
    const auto name = box.snapshot().name;
    return !name || name->view() == "RADIO101";
}

}  // namespace

/// Empty until something is published.
// uses-cert: stamp GOLD 419E-40AD-CF12-2B05
TEST(RdsBox, HoldsThePublished)
{
    radio::RdsBox box;
    EXPECT_FALSE(box.snapshot().name.has_value());
    box.publish(named("RADIO101"));
    ASSERT_TRUE(box.snapshot().name.has_value());
    EXPECT_EQ(box.snapshot().name->view(), "RADIO101");
}

/// A reader never sees half a picture.
// uses-cert: stamp GOLD 28EC-715B-CACA-20B1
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
