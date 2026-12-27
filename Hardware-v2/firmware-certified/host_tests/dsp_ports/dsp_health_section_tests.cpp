// uses-cert: stamp-file GOLD C2EF-5B4D-5B09-0FDB
/// @file
/// Tests of the "dsp" member of the health card.

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <string>
#include <string_view>

#include "../section_text.hpp"
#include "dsp/eq_preset.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp_ports/dsp_health_constants.hpp"
#include "dsp_ports/dsp_health_section.hpp"
#include "dsp_ports_test_constants.hpp"

namespace dsp_ports {
namespace {

namespace mixer = dsp::mixer;
using Ms = core::Delay<core::ms>;

/// The times of a radio that has carried out no command.
constexpr std::string_view kNoTimes =
    R"("longest_ms":{"curve":0,"scene":0,"route":0,"volume":0,)"
    R"("correction":0,"switch":0,"sound":0,"profile":0})";

/// The times when each is at the largest printed.
constexpr std::string_view kCappedTimes =
    R"("longest_ms":{"curve":65535,"scene":65535,"route":65535,)"
    R"("volume":65535,"correction":65535,"switch":65535,)"
    R"("sound":65535,"profile":65535})";

/// The member holding these times and then that, if anything.
// uses-cert: stamp GOLD C1DD-0A9D-5480-54E9
std::string member(std::string_view times, std::string_view then = "")
{
    return "{" + std::string(times) + std::string(then) + "}";
}

/// The longest times when every kind took as long as can be told.
// uses-cert: stamp GOLD F175-33C6-A037-AD40
dsp::LongestCommands endless()
{
    dsp::LongestCommands longest;
    for (std::size_t at = 0; at < dsp::kCommandKinds; ++at) {
        longest.keep(static_cast<dsp::CommandKind>(at),
            Ms{std::numeric_limits<core::ms::Rep>::max()});
    }
    return longest;
}

/// A section bound to its own snapshot.
// uses-cert: stamp GOLD 5C95-A380-2DCC-301C
struct BoundSection {
    // uses-cert: stamp GOLD 30CB-9F35-3F41-0E7F
    BoundSection() { section.bind(snapshot); }

    /// The value of the member as it is now.
    // uses-cert: stamp GOLD 8F33-532E-73C3-188D
    std::string text() const
    {
        return boot_test::textOf(section.renderValue()).value_or("");
    }

    dsp::AudioSnapshot snapshot;
    DspHealthSection section;
};

/// The radio scene playing with that held back by the start.
// uses-cert: stamp GOLD DCD8-D6ED-29F7-2E64
dsp::PlayingSound holding(const dsp::StartHold& hold)
{
    const mixer::SceneId radio{mixer::FactoryScene::Radio};
    dsp::PlayingSound playing{
        mixer::factoryScene(mixer::FactoryScene::Radio), radio,
        dsp::MixerInput::Radio,
        dsp::factoryCurve(dsp::FactoryPreset::Neutral),
        dsp::PresetId{dsp::FactoryPreset::Neutral},
        {mixer::OutputPower::Off}};
    playing.withheld = dsp::Withheld{hold, dsp::ActiveScene{radio}};
    return playing;
}

// uses-cert: stamp GOLD AC9D-CD17-D984-5ADC
TEST(DspHealthSection, IsNamedDspAndEmptyBeforeItIsBound)
{
    const DspHealthSection section;
    EXPECT_EQ(section.name().text(), "dsp");
    EXPECT_EQ(boot_test::textOf(section.renderValue()), "{}");
}

// uses-cert: stamp GOLD 9317-1B3B-6DDD-47C4
TEST(DspHealthSection, ShowsZeroTimesBeforeAnyCommand)
{
    const BoundSection bound;
    EXPECT_EQ(bound.text(), member(kNoTimes));
}

/// A time of its own for each kind tells a key that shows another's.
// uses-cert: stamp GOLD 401F-59C0-2AC7-DD89
TEST(DspHealthSection, ShowsTheTimeOfEachKindUnderItsKey)
{
    BoundSection bound;
    dsp::LongestCommands longest;
    for (std::size_t at = 0; at + 1 < dsp::kCommandKinds; ++at) {
        longest.keep(static_cast<dsp::CommandKind>(at),
            Ms{static_cast<core::ms::Rep>(at + 1)});
    }
    bound.snapshot.publishLongest(longest);
    EXPECT_EQ(bound.text(),
        R"({"longest_ms":{"curve":1,"scene":2,"route":3,"volume":4,)"
        R"("correction":5,"switch":6,"sound":7,"profile":8}})");
}

// uses-cert: stamp GOLD 1818-9AAB-F113-1243
TEST(DspHealthSection, NeverShowsTheOtherCommands)
{
    BoundSection bound;
    dsp::LongestCommands longest;
    longest.keep(dsp::CommandKind::Other, Ms{kDspLongestCapMs});
    bound.snapshot.publishLongest(longest);
    EXPECT_EQ(bound.text(), member(kNoTimes));
}

// uses-cert: stamp GOLD 510D-0044-6F17-02BB
TEST(DspHealthSection, ReadsTheTimesAnewEveryTime)
{
    BoundSection bound;
    EXPECT_EQ(bound.text(), member(kNoTimes));
    bound.snapshot.publishLongest(endless());
    EXPECT_EQ(bound.text(), member(kCappedTimes));
}

/// Every time at the largest printed, with the longer of what the start can
/// hold back, and room left for the next kind.
// uses-cert: stamp GOLD 78D8-CFB0-6559-F901
TEST(DspHealthSection, FitsItsShareAtItsWorst)
{
    BoundSection bound;
    bound.snapshot.publishLongest(endless());
    bound.snapshot.publishSound(holding(dsp::MixerInput::Bluetooth));
    EXPECT_EQ(bound.text(),
        member(kCappedTimes, R"(,"withheld_input":"bluetooth")"));
    EXPECT_LE(bound.text().size() + test::kDspSectionSpareBytes,
        kDspSectionBytes);
}

/// The longest input name is the longest thing the start holds back.
// uses-cert: stamp GOLD 680A-4B1A-5531-2215
TEST(DspHealthSection, NamesEveryInputAfterTheTimes)
{
    BoundSection bound;
    for (const auto& [input, expected] :
         {std::pair{dsp::MixerInput::Radio,
                    R"(,"withheld_input":"radio")"},
          std::pair{dsp::MixerInput::Bluetooth,
                    R"(,"withheld_input":"bluetooth")"},
          std::pair{dsp::MixerInput::Esp32,
                    R"(,"withheld_input":"esp32")"}}) {
        bound.snapshot.publishSound(holding(input));
        EXPECT_EQ(bound.text(), member(kNoTimes, expected));
    }
}

/// A scene refused for another reason is said as such, with no input.
// uses-cert: stamp GOLD 58F6-52F2-940B-4E37
TEST(DspHealthSection, SaysARefusedSceneWithoutNamingAnInput)
{
    BoundSection bound;
    bound.snapshot.publishSound(holding(dsp::SceneRefused{}));
    EXPECT_EQ(bound.text(),
        member(kNoTimes, R"(,"start":"scene_refused")"));
}

}  // namespace
}  // namespace dsp_ports
