// uses-cert: stamp-file GOLD 2B92-0A66-9407-D77C
/// @file
/// Host tests of the scan section of the health card.

#include <gtest/gtest.h>

#include <cstddef>
#include <utility>

#include "boot/health_section_constants.hpp"
#include "fake_radio_time.hpp"
#include "longest_scan.hpp"
#include "radio/fm_constants.hpp"
#include "radio/scan_constants.hpp"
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

/// The last refused command of a scan, by channel, opcode and error.
// uses-cert: stamp GOLD 07BE-8EBF-085B-D1E5
TEST(ScanHealthSection, namesTheLastCommandTheChipRefused)
{
    Rig rig;
    rig.box.begin({});
    const radio::ScanFault fault{core::Frequency<core::kHz>{
                                     radio::kFmBandBottomKhz},
                                 radio::kOpFmTuneFreq,
                                 radio::RadioError::Timeout};
    rig.box.finish({.completeness = radio::ScanCompleteness::Incomplete,
                    .tally = {.skipped = 1, .fault = fault}});

    EXPECT_EQ(rig.section.renderValue()->text(),
              R"({"state":"done","kind":"full","ms":0,"complete":false,)"
              R"("fault":{"khz":87500,"cmd":48,"error":"timeout"}})");
}

/// A band that did not boot: a fault on no channel and with no command of
/// the chip, the error of the band change.
// uses-cert: stamp GOLD 76AB-51EF-0421-CE70
TEST(ScanHealthSection, namesABandThatDidNotBoot)
{
    Rig rig;
    rig.box.begin({.kind = radio::ScanKind::AntennaCurve,
                   .band = radio::Band::Dab});
    const radio::ScanFault fault{core::Frequency<core::kHz>{0},
                                 radio::kBandChangeFaultCommand,
                                 radio::RadioError::ImageCorrupt};
    rig.box.finish({.state = radio::ScanState::Failed,
                    .tally = {.fault = fault}});

    EXPECT_EQ(rig.section.renderValue()->text(),
              R"({"state":"failed","kind":"curve","ms":0,"complete":true,)"
              R"("fault":{"khz":0,"cmd":0,"error":"image_corrupt"}})");
}

/// A crystal job has its name too: the table of the kinds has one for each.
// uses-cert: stamp GOLD 98CF-BC59-B1B4-68A7
TEST(ScanHealthSection, namesACrystalJob)
{
    Rig rig;
    rig.box.begin({.kind = radio::ScanKind::Crystal});
    rig.box.finish({});

    EXPECT_EQ(rig.section.renderValue()->text(),
              R"({"state":"done","kind":"crystal","ms":0,"complete":true})");
}

/// The longest value: the longest names, numbers of the most digits and
/// a fault with each error stays within the quota of a section.
// uses-cert: stamp GOLD 8D7B-AE48-B707-B7F8
TEST(ScanHealthSection, theWorstCaseFitsTheQuotaOfASection)
{
    radio_health_test::FixedScanSource source;
    const radio_health::ScanHealthSection section{source};
    const auto last = std::to_underlying(radio::kLastRadioError);
    for (std::size_t error = 0; error <= last; ++error) {
        source.value = radio_health_test::longestScan(
            static_cast<radio::RadioError>(error));
        EXPECT_LE(section.renderValue()->text().size(),
                  boot::kMaxHealthSectionBytes);
    }
}

}  // namespace
