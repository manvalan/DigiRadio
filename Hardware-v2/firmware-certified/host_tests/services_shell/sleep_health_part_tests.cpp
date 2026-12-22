// uses-cert: stamp-file GOLD 826B-6A90-A7E1-1D93
/// @file
/// Tests of the part "sleep" of the "services" health section.
#include <gtest/gtest.h>

#include <string>

#include "api/json_reader.hpp"
#include "sleep_health_test_constants.hpp"
#include "svc_shell/sleep_health_part.hpp"
#include "../section_text.hpp"

namespace {

using namespace svc_shell_test;

/// Answers the status the test sets.
// uses-cert: stamp GOLD 486B-DE55-0303-A96E
class FakeSleepControl final : public svc::ISleepControl {
public:
    /// The status, open to the test.
    // uses-cert: stamp GOLD 2148-CD1F-077D-C54B
    [[nodiscard]] svc::SleepStatus& shown() noexcept { return shown_; }

    /// Accepts anything.
    // uses-cert: stamp GOLD 8C41-5443-7BD1-C570
    std::expected<void, svc::SleepRequestError> request(
        const svc::SleepRequest&) override
    {
        return {};
    }

    /// What the test set.
    // uses-cert: stamp GOLD 46EB-C1B0-8BB9-CCC6
    svc::SleepStatus status() const override { return shown_; }

private:
    svc::SleepStatus shown_;
};

/// The value written for that status.
// uses-cert: stamp GOLD CFA2-9D67-0442-7965
std::string written(const svc::SleepStatus& status)
{
    FakeSleepControl control;
    control.shown() = status;
    const svc_shell::SleepHealthPart part(control);
    return boot_test::textOf(part.renderValue()).value_or("");
}

// uses-cert: stamp GOLD 7C02-C1E6-8F63-99BF
TEST(SleepHealthPart, IsNamedSleepAndWritesPhaseTimeAndFailures)
{
    FakeSleepControl control;
    EXPECT_EQ(svc_shell::SleepHealthPart(control).name().text(), "sleep");
    EXPECT_EQ(written(kFading), kFadingJson);
}

// uses-cert: stamp GOLD 1120-E857-623C-DA06
TEST(SleepHealthPart, StaysInItsShareAtItsLongest)
{
    const std::string json = written(kLongest);
    EXPECT_EQ(json, kLongestJson);
    EXPECT_LE(json.size(), kSleepValueRoom);
}

// uses-cert: stamp GOLD C5AA-F59A-370E-ECAE
TEST(SleepHealthPart, NamesEveryPhaseInValidJson)
{
    for (std::size_t index = 0; index < kPhases.size(); ++index) {
        const std::string json =
            written({kPhases[index], core::Delay<core::s>{0}, 0});
        EXPECT_NE(json.find(kWords[index]), std::string::npos);
        EXPECT_TRUE(api::JsonReader::parse(json));
    }
}

}  // namespace
