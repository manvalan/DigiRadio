// uses-cert: stamp-file GOLD 7969-A00C-7E74-627A
/// @file
/// Tests of the check of the seconds the SNTP client gives.
#include <gtest/gtest.h>

#include <optional>

#include "clock_shell_test_constants.hpp"
#include "svc_shell/sntp_delivery.hpp"

namespace {

using namespace svc_shell_test;

/// Keeps what it was told.
// uses-cert: stamp GOLD 56CF-EF0A-D4DC-58CC
class Listener final : public svc_shell::ISntpListener {
public:
    // uses-cert: stamp GOLD 57A8-D4EC-9F03-70AC
    void onTime(svc::UtcTime utc) override { time_ = utc; }

    // uses-cert: stamp GOLD EDD7-F947-DAD3-B3F0
    void onInvalidTime() override { ++invalid_; }

    /// The last time, if any.
    // uses-cert: stamp GOLD 4D3D-8706-5A7A-95EC
    [[nodiscard]] std::optional<svc::UtcTime> time() const { return time_; }

    /// How many invalid times.
    // uses-cert: stamp GOLD D33A-9EFF-24B2-B983
    [[nodiscard]] int invalid() const { return invalid_; }

private:
    std::optional<svc::UtcTime> time_;
    int invalid_{0};
};

// uses-cert: stamp GOLD 8FD6-32EC-3D8E-3440
TEST(SntpDelivery, GivesTheSecondsThatAUtcTimeCanHold)
{
    for (const std::int64_t seconds :
         {std::int64_t{0}, kWednesdayNoonUtc, kLastUtcSecond}) {
        Listener listener;
        svc_shell::deliverSntpSeconds(seconds, listener);
        EXPECT_EQ(listener.time(),
                  svc::UtcTime{core::Delay<core::s>{seconds}});
        EXPECT_EQ(listener.invalid(), 0);
    }
}

// uses-cert: stamp GOLD 55C7-B099-CA31-C999
TEST(SntpDelivery, ReportsTheSecondsOutsideTheRange)
{
    for (const std::int64_t seconds :
         {std::int64_t{-1}, kLastUtcSecond + 1}) {
        Listener listener;
        svc_shell::deliverSntpSeconds(seconds, listener);
        EXPECT_FALSE(listener.time().has_value());
        EXPECT_EQ(listener.invalid(), 1);
    }
}

}  // namespace
