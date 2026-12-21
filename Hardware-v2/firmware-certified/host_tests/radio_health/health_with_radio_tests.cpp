// uses-cert: stamp-file GOLD 84F5-10AE-6133-DBB6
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

// uses-cert: stamp GOLD 7F87-C581-EF24-BB26
TEST(HealthWithRadio, keepsTheBoardReportAndAddsTheRadio)
{
    const FakeBoard board;
    radio_test::FakeRadioHealthSource radio;
    radio.value.analog = true;
    const radio_health::HealthWithRadio source(board, radio);
    const boot::HealthReport report = source.report();
    EXPECT_TRUE(report.confirmed);
    EXPECT_EQ(report.radio.tuner,
              R"({"analog":true,"band":"none","booted":false,"boot_ms":0})");
    const std::string card = boot::renderHealth(report, boot::BuildInfo{});
    EXPECT_NE(card.find(R"("radio":{"analog":true,)"), std::string::npos);
}

// uses-cert: stamp GOLD 99B5-8576-1707-0B5D
TEST(HealthWithRadio, readsTheRadioAtEveryReport)
{
    const FakeBoard board;
    radio_test::FakeRadioHealthSource radio;
    const radio_health::HealthWithRadio source(board, radio);
    EXPECT_EQ(source.report().radio.tuner, R"({"analog":false})");
    radio.value.analog = true;
    EXPECT_NE(source.report().radio.tuner, R"({"analog":false})");
}

}  // namespace
