// uses-cert: stamp-file GOLD C61E-A335-94C8-8E72
/// @file
/// Host tests of the scan section of the health card.

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <utility>

#include "boot/health_section_constants.hpp"
#include "fake_radio_time.hpp"
#include "radio/fm_constants.hpp"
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

/// A source that publishes the report it is given.
// uses-cert: stamp GOLD 1CA1-2710-8E7F-94CF
class FixedScanSource final : public radio::IScanSource {
public:
    /// The report.
    radio::ScanReport value{};

    /// See the interface.
    // uses-cert: stamp GOLD 40A9-8635-85CD-40A3
    [[nodiscard]] radio::ScanReport report() const override
    {
        return value;
    }

    /// None.
    // uses-cert: stamp GOLD CDFE-9835-A9F1-4635
    [[nodiscard]] std::size_t copyFm(
        std::size_t, std::span<std::optional<radio::FoundFm>>) const override
    {
        return 0;
    }

    /// None.
    // uses-cert: stamp GOLD D6BA-6E21-4FAF-8DCB
    [[nodiscard]] std::size_t copyDab(
        std::size_t,
        std::span<std::optional<radio::FoundDab>>) const override
    {
        return 0;
    }

    /// None.
    // uses-cert: stamp GOLD A712-F4C3-0D97-B14E
    [[nodiscard]] std::size_t copyPoints(
        std::size_t,
        std::span<std::optional<radio::SpectrumPoint>>) const override
    {
        return 0;
    }
};

/// The longest value: the longest names, numbers of the most digits and
/// a fault with each error stays within the quota of a section.
// uses-cert: stamp GOLD B98B-E3DF-9CD6-977E
TEST(ScanHealthSection, theWorstCaseFitsTheQuotaOfASection)
{
    FixedScanSource source;
    const radio_health::ScanHealthSection section{source};
    source.value.state = radio::ScanState::Running;
    source.value.kind = radio::ScanKind::Spectrum;
    source.value.completeness = radio::ScanCompleteness::Incomplete;
    source.value.duration = core::Delay<core::ms>{
        std::numeric_limits<core::Delay<core::ms>::Rep>::min()};
    const auto last = std::to_underlying(radio::kLastRadioError);
    for (std::size_t error = 0; error <= last; ++error) {
        source.value.tally.fault = radio::ScanFault{
            core::Frequency<core::kHz>{std::numeric_limits<
                core::Frequency<core::kHz>::Rep>::min()},
            std::numeric_limits<std::uint8_t>::max(),
            static_cast<radio::RadioError>(error)};
        EXPECT_LE(section.renderValue()->text().size(),
                  boot::kMaxHealthSectionBytes);
    }
}

}  // namespace
