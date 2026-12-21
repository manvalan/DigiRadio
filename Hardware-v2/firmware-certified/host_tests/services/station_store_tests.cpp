// uses-cert: stamp-file GOLD CBC4-45B3-47E7-032D
/// @file
/// Tests of the station list kept in the key-value store.
#include <gtest/gtest.h>

#include "fake_key_value_store.hpp"
#include "station_test_constants.hpp"
#include "svc/station_constants.hpp"
#include "svc/station_store.hpp"

namespace {

using namespace station_test;
using svc::StationStore;

}  // namespace

/// A radio with no saved list starts empty and writes nothing.
// uses-cert: stamp GOLD 5869-68A3-324B-2378
TEST(StationStoreTest, LoadsAnEmptyListWhenTheKeyHoldsNothing)
{
    FakeKeyValueStore flash;
    StationStore store(flash);
    ASSERT_TRUE(store.load().has_value());
    EXPECT_TRUE(store.list().empty());
    EXPECT_EQ(flash.state().reads, 1);
    EXPECT_EQ(flash.state().writes, 0);
}
