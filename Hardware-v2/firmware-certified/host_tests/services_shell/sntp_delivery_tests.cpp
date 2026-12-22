// uses-cert: stamp-file GOLD 41D0-4CA6-E563-D2B8
/// @file
/// Tests of the check of the seconds the SNTP client gives.
#include <gtest/gtest.h>

#include <optional>

#include "clock_shell_test_constants.hpp"
#include "svc_shell/sntp_delivery.hpp"

namespace {

using namespace svc_shell_test;

/// Keeps what it was told.
// uses-cert: stamp GOLD 846A-28FF-F767-9A68
class Listener final : public svc_shell::ISntpListener {
public:
    // uses-cert: stamp GOLD E7BE-D4EF-4E32-B74A
    void onTime(svc::UtcTime utc) override { time_ = utc; }

    // uses-cert: stamp GOLD 103C-B403-9786-0D71
    void onInvalidTime() override { ++invalid_; }

    /// The last time, if any.
    // uses-cert: stamp GOLD C38D-4958-FCCC-4D87
    [[nodiscard]] std::optional<svc::UtcTime> time() const { return time_; }

    /// How many invalid times.
    // uses-cert: stamp GOLD FDBB-4AB8-C39C-A4A8
    [[nodiscard]] int invalid() const { return invalid_; }

private:
    std::optional<svc::UtcTime> time_;
    int invalid_{0};
};

// uses-cert: stamp GOLD 939F-30E7-0E35-F5EF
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

// uses-cert: stamp GOLD 3150-0F5C-3DF9-39FC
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
