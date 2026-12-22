// uses-cert: stamp-file GOLD 9FB4-DD97-FC67-0691
/// @file
/// Host tests of the published list of services.

#include <thread>

#include <gtest/gtest.h>

#include "radio/service_list_box.hpp"

namespace {

// uses-cert: stamp GOLD 2A5E-0ACE-7E76-C0A4
TEST(ServiceListBox, HoldsNothingUntilPublished)
{
    const radio::ServiceListBox box;
    EXPECT_FALSE(box.catalog().has_value());
}

// uses-cert: stamp GOLD C22E-7009-0347-4AA0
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
