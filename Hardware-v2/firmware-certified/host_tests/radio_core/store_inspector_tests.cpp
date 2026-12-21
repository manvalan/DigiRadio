// uses-cert: stamp-file GOLD AFC2-3D52-0729-50E2
/// @file
/// Host tests of the reading of the image store state.

#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "fake_flash_reader.hpp"
#include "image_test_constants.hpp"
#include "radio/store_inspector.hpp"
#include "store_test_constants.hpp"

namespace {

/// The report of a flash, read through a small scratch buffer.
// uses-cert: stamp GOLD 74D4-2C5B-BA42-07C0
radio::StoreReport inspect(const radio::IFlashReader& flash)
{
    std::array<std::uint8_t, radio_test::kInspectScratch> scratch{};
    return radio::inspectStore(flash, scratch);
}

}  // namespace

/// Erased flash, or a flash that gives no header, holds no store.
// uses-cert: stamp GOLD 9FA5-45F8-37DD-39AA
TEST(StoreInspector, ReportsAnErasedStoreAsAbsent)
{
    radio_test::FakeFlashReader flash;
    flash.erase();
    EXPECT_EQ(inspect(flash).state, radio::StoreState::Absent);
    flash.cutAt(0);
    EXPECT_EQ(inspect(flash).state, radio::StoreState::Absent);
}
