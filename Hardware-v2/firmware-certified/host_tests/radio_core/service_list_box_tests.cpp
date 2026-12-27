// uses-cert: stamp-file GOLD B2C4-26A2-8D2B-7FCF
/// @file
/// Host tests of the published list of services.

#include <thread>

#include <gtest/gtest.h>

#include "radio/service_list_box.hpp"

namespace {

// uses-cert: stamp GOLD 6F3B-1B24-D0E5-E191
TEST(ServiceListBox, HoldsNothingUntilPublished)
{
    const radio::ServiceListBox box;
    EXPECT_FALSE(box.catalog().has_value());
}

// uses-cert: stamp GOLD A2E0-B8BA-08BA-08C5
TEST(ServiceListBox, HandsOutTheLastListAndWithdrawsIt)
{
    radio::ServiceListBox box;
    radio::ServiceList list;
    list.append(radio::DabService{});
    box.publish(list);
    std::thread reader([&] { static_cast<void>(box.catalog()); });
    ASSERT_TRUE(box.catalog().has_value());
    EXPECT_EQ(box.catalog()->services().size(), 1);
    box.publish(std::nullopt);
    reader.join();
    EXPECT_FALSE(box.catalog().has_value());
}

/// Services are there only in a published list that has one.
// uses-cert: stamp GOLD 5DB7-DE4F-138E-B4FC
TEST(ServiceListBox, HasServicesOnlyInAPublishedListWithOne)
{
    radio::ServiceListBox box;
    EXPECT_FALSE(box.hasServices());
    box.publish(radio::ServiceList{});
    EXPECT_FALSE(box.hasServices());
    radio::ServiceList list;
    list.append(radio::DabService{});
    box.publish(list);
    EXPECT_TRUE(box.hasServices());
    box.publish(std::nullopt);
    EXPECT_FALSE(box.hasServices());
}

}  // namespace
