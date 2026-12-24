// uses-cert: stamp-file GOLD 022C-9E0F-054A-DB54
/// @file
/// Host tests of the scan section of the health card.

#include <gtest/gtest.h>

#include "fake_radio_time.hpp"
#include "radio/scan_box.hpp"
#include "radio_health/scan_health_section.hpp"

namespace {

/// The section over the real scan data.
// uses-cert: stamp GOLD 820E-90B8-8915-71F8
struct Rig {
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
    radio_health::ScanHealthSection section{box};
};

// uses-cert: stamp GOLD 6654-BB55-C591-AB55
TEST(ScanHealthSection, saysIdleBeforeAnyScan)
{
    Rig rig;

    EXPECT_EQ(rig.section.name().text(), "scan");
    EXPECT_EQ(rig.section.renderValue()->text(),
              R"({"state":"idle","kind":"full","ms":0,"complete":true})");
}

// uses-cert: stamp GOLD E61D-D25B-92FF-B4B4
TEST(ScanHealthSection, saysHowTheLastScanEnded)
{
    Rig rig;
    rig.box.begin({.kind = radio::ScanKind::Seek});
    rig.time.waitMs(2);
    rig.box.finish({.state = radio::ScanState::Failed,
                    .completeness = radio::ScanCompleteness::Incomplete});

    EXPECT_EQ(rig.section.renderValue()->text(),
              R"({"state":"failed","kind":"seek","ms":2,"complete":false})");
}

}  // namespace
