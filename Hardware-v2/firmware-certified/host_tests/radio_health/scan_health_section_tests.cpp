// uses-cert: stamp-file GOLD 9DA0-F097-0301-5B4B
/// @file
/// Host tests of the scan section of the health card.

#include <gtest/gtest.h>

#include "fake_radio_time.hpp"
#include "radio/scan_box.hpp"
#include "radio_health/scan_health_section.hpp"

namespace {

/// The section over the real scan data.
// uses-cert: stamp GOLD 9AD3-47BC-64C3-C3B2
struct Rig {
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
    radio_health::ScanHealthSection section{box};
};

// uses-cert: stamp GOLD 2A42-6CA2-5694-DC52
TEST(ScanHealthSection, saysIdleBeforeAnyScan)
{
    Rig rig;

    EXPECT_EQ(rig.section.name(), "scan");
    EXPECT_EQ(rig.section.renderValue(),
              R"({"state":"idle","kind":"full","ms":0,"complete":true})");
}

// uses-cert: stamp GOLD 303C-9185-15F6-E525
TEST(ScanHealthSection, saysHowTheLastScanEnded)
{
    Rig rig;
    rig.box.begin({.kind = radio::ScanKind::Seek});
    rig.time.waitMs(2);
    rig.box.finish({.state = radio::ScanState::Failed,
                    .completeness = radio::ScanCompleteness::Incomplete});

    EXPECT_EQ(rig.section.renderValue(),
              R"({"state":"failed","kind":"seek","ms":2,"complete":false})");
}

}  // namespace
