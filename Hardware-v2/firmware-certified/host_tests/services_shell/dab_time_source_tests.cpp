// uses-cert: stamp-file GOLD 4BA0-2B44-E7BB-E886
/// @file
/// Tests of the source of the time of the DAB multiplex.
#include <gtest/gtest.h>

#include <optional>

#include "clock_shell_test_constants.hpp"
#include "svc_shell/dab_time_source.hpp"

namespace {

using namespace svc_shell_test;

/// Answers the reading the test chose.
// uses-cert: stamp GOLD 82FC-F556-AC3E-C8A1
class FakeDabTime final : public radio::IDabTimeSource {
public:
    /// Sets the reading answered from now on.
    // uses-cert: stamp GOLD 66C0-196F-9B23-2982
    void set(const radio::DabTimeReading& reading) { reading_ = reading; }

    // uses-cert: stamp GOLD ACD3-ABFD-8E12-5B26
    std::optional<radio::DabTimeReading> latestTime() const override
    {
        return reading_;
    }

private:
    std::optional<radio::DabTimeReading> reading_;
};

// uses-cert: stamp GOLD 6A4B-3707-4786-1A4E
TEST(DabTimeSource, IsSilentBeforeTheFirstReading)
{
    const FakeDabTime radio;
    const svc_shell::DabTimeSource source{radio};
    EXPECT_FALSE(source.latest().has_value());
}

// uses-cert: stamp GOLD 6BDB-8288-CF6A-8495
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
