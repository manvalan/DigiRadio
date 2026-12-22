// uses-cert: stamp-file GOLD 4DE0-6DC3-4FB2-C284
/// @file
/// Tests of the source of the time of the DAB multiplex.
#include <gtest/gtest.h>

#include <optional>

#include "clock_shell_test_constants.hpp"
#include "svc_shell/dab_time_source.hpp"

namespace {

using namespace svc_shell_test;

/// Answers the reading the test chose.
// uses-cert: stamp GOLD EB10-6954-C083-F2CF
class FakeDabTime final : public radio::IDabTimeSource {
public:
    /// Sets the reading answered from now on.
    // uses-cert: stamp GOLD 4A70-396D-3F77-C622
    void set(const radio::DabTimeReading& reading) { reading_ = reading; }

    // uses-cert: stamp GOLD 59AB-C354-A49E-ED61
    std::optional<radio::DabTimeReading> latestTime() const override
    {
        return reading_;
    }

private:
    std::optional<radio::DabTimeReading> reading_;
};

// uses-cert: stamp GOLD 5402-8E81-FDD9-A67D
TEST(DabTimeSource, IsSilentBeforeTheFirstReading)
{
    const FakeDabTime radio;
    const svc_shell::DabTimeSource source{radio};
    EXPECT_FALSE(source.latest().has_value());
}

// uses-cert: stamp GOLD E3D5-AC8A-C8FF-1B8C
TEST(DabTimeSource, TurnsAReadingIntoADabSample)
{
    FakeDabTime radio;
    const core::Delay<core::s> noon{kWednesdayNoonUtc};
    const core::Instant<core::ms> readAt{core::Delay<core::ms>{kReadAtMs}};
    radio.set({noon, readAt});
    const svc_shell::DabTimeSource source{radio};
    const svc::TimeSample expected{svc::UtcTime{noon}, readAt,
                                   svc::TimeSource::Dab};
    EXPECT_EQ(source.latest(), expected);
}

}  // namespace
