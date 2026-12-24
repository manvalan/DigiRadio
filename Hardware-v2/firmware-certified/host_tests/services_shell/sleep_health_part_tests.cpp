// uses-cert: stamp-file GOLD CF7D-580E-2FCD-0B94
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
// uses-cert: stamp GOLD 9C15-819D-26A9-CD4D
class FakeSleepControl final : public svc::ISleepControl {
public:
    /// The status, open to the test.
    // uses-cert: stamp GOLD 923E-B77D-B58A-C0BA
    [[nodiscard]] svc::SleepStatus& shown() noexcept { return shown_; }

    /// Accepts anything.
    // uses-cert: stamp GOLD 5D27-AA75-FC2F-DA62
    std::expected<void, svc::SleepRequestError> request(
        const svc::SleepRequest&) override
    {
        return {};
    }

    /// What the test set.
    // uses-cert: stamp GOLD 76E8-7F8C-BBA3-9E7B
    svc::SleepStatus status() const override { return shown_; }

private:
    svc::SleepStatus shown_;
};

/// The value written for that status.
// uses-cert: stamp GOLD DD7D-2EE2-2429-3E00
std::string written(const svc::SleepStatus& status)
{
    FakeSleepControl control;
    control.shown() = status;
    const svc_shell::SleepHealthPart part(control);
    return boot_test::textOf(part.renderValue()).value_or("");
}

// uses-cert: stamp GOLD 5ADB-D368-2FCE-6338
TEST(SleepHealthPart, IsNamedSleepAndWritesPhaseTimeAndFailures)
{
    FakeSleepControl control;
    EXPECT_EQ(svc_shell::SleepHealthPart(control).name().text(), "sleep");
    EXPECT_EQ(written(kFading), kFadingJson);
}

// uses-cert: stamp GOLD 6522-73E3-197C-A989
TEST(SleepHealthPart, StaysInItsShareAtItsLongest)
{
    const std::string json = written(kLongest);
    EXPECT_EQ(json, kLongestJson);
    EXPECT_LE(json.size(), kSleepValueRoom);
}

// uses-cert: stamp GOLD F1DB-4465-609E-D27C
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
