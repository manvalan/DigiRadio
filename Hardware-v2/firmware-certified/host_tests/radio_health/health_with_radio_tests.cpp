// uses-cert: stamp-file GOLD 4A97-2F98-28AD-1D5B
/// @file
/// Host tests of the report completed with the radio.

#include <gtest/gtest.h>

#include "boot/health_render.hpp"
#include "fake_radio_health_source.hpp"
#include "radio_health/health_with_radio.hpp"

namespace {

/// A board source with a fixed uptime and a confirmed image.
// uses-cert: stamp GOLD 3C8D-14AB-2ED1-AA3A
class FakeBoard final : public boot::IHealthSource {
public:
    // uses-cert: stamp GOLD 8250-850F-5645-29F1
    [[nodiscard]] boot::HealthReport report() const override
    {
        boot::HealthReport report{};
        report.confirmed = true;
        return report;
    }
};

// uses-cert: stamp GOLD 5EBD-F6A6-A0FF-59B7
TEST(HealthWithRadio, keepsTheBoardReportAndAddsTheRadio)
{
    const FakeBoard board;
    radio_test::FakeRadioHealthSource radio;
    radio.value.analog = true;
    const radio_health::HealthWithRadio source(
        board, radio, radio_health::RadioDetail::Full);
    const boot::HealthReport report = source.report();
    EXPECT_TRUE(report.confirmed);
    EXPECT_EQ(report.radio.tuner,
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0})");
    const std::string card = boot::renderHealth(report, boot::BuildInfo{});
    EXPECT_NE(card.find(R"("radio":{"analog":true,)"), std::string::npos);
}

// uses-cert: stamp GOLD 5C83-2A98-4FCF-B5F4
TEST(HealthWithRadio, readsTheRadioAtEveryReport)
{
    const FakeBoard board;
    radio_test::FakeRadioHealthSource radio;
    const radio_health::HealthWithRadio source(
        board, radio, radio_health::RadioDetail::Full);
    EXPECT_EQ(source.report().radio.tuner, R"({"analog":false})");
    radio.value.analog = true;
    EXPECT_NE(source.report().radio.tuner, R"({"analog":false})");
}

// uses-cert: stamp GOLD 7C13-451E-B0A8-2060
TEST(HealthWithRadio, writesTheDetailItWasBuiltWith)
{
    const FakeBoard board;
    radio_test::FakeRadioHealthSource radio;
    radio.value.analog = true;
    const radio_health::HealthWithRadio source(
        board, radio, radio_health::RadioDetail::Brief);
    EXPECT_EQ(source.report().radio.tuner,
              R"({"band":"none","booted":false})");
}

}  // namespace
