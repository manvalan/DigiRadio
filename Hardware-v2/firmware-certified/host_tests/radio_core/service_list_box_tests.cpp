// uses-cert: stamp-file GOLD 1276-EC62-16C1-DD1C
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

}  // namespace
