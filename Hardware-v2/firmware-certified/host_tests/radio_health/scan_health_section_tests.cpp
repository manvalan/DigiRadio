// uses-cert: stamp-file GOLD 7C48-643F-B891-C6AB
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

// uses-cert: stamp GOLD A8C1-83D9-CB2E-482B
TEST(ScanHealthSection, saysIdleBeforeAnyScan)
{
    Rig rig;

    EXPECT_EQ(rig.section.name().text(), "scan");
    EXPECT_EQ(rig.section.renderValue()->text(),
              R"({"state":"idle","kind":"full","ms":0,"complete":true})");
}

// uses-cert: stamp GOLD DAD5-6EA4-96A6-73A1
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
