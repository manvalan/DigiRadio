// uses-cert: stamp-file GOLD 2C3B-141D-ECCD-0291
/// @file
/// Host tests of the longest command times in the health part of the sound:
/// the contract of services.sound.longest_ms.

#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "boot/group_health_section.hpp"
#include "boot/health_group_constants.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp_ports/active_sound_keeper.hpp"
#include "dsp_ports/active_sound_store.hpp"
#include "sound_longest_test_constants.hpp"
#include "services/fake_key_value_store.hpp"

namespace {

using dsp::CommandKind;

/// The keeper over one empty fake store, its record loaded.
// uses-cert: stamp GOLD 1B5E-8169-E698-BA34
struct Sound {
    // uses-cert: stamp GOLD 0A10-22C7-2E80-56D5
    Sound() { active.load(); }

    /// The text of the health part.
    // uses-cert: stamp GOLD 5A6F-CC00-A88B-7162
    [[nodiscard]] std::string value() const
    {
        const auto rendered = keeper.renderValue();
        return rendered ? std::string{rendered->text()} : std::string{};
    }

    station_test::FakeKeyValueStore store;
    dsp_ports::ActiveSoundStore active{store};
    dsp_ports::SoundRecords records{store};
    dsp::AudioSnapshot snapshot;
    dsp_ports::ActiveSoundKeeper keeper{snapshot, active, records};
};

/// Publishes the same time for every kind.
// uses-cert: stamp GOLD 2F61-5E3D-61E0-191F
void publishEvery(dsp::AudioSnapshot& snapshot, core::Delay<core::ms> took)
{
    dsp::LongestCommands longest;
    for (auto kind : {CommandKind::Curve, CommandKind::Scene,
                      CommandKind::Route, CommandKind::Volume,
                      CommandKind::Correction, CommandKind::Other}) {
        longest.keep(kind, took);
    }
    snapshot.publishLongest(longest);
}

/// Another part of the services group, under its name.
// uses-cert: stamp GOLD 9697-AC2F-5A5D-63E1
class Named final : public boot::IHealthSection {
public:
    // uses-cert: stamp GOLD 41E1-7C29-C7C3-0FE6
    explicit Named(boot::SectionName name) : name_(name) {}

    // uses-cert: stamp GOLD 43EE-D2CE-B93A-930E
    [[nodiscard]] boot::SectionName name() const override
    {
        return name_;
    }

    // uses-cert: stamp GOLD F98E-1C7A-B9C7-DFD0
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override
    {
        return boot::sectionValueOrNone("{}");
    }

private:
    boot::SectionName name_;
};

}  // namespace

// uses-cert: stamp GOLD 736E-633B-ABAD-5263
TEST(SoundHealth, EndsWithTheLongestTimeOfEachKind)
{
    Sound sound;
    dsp::LongestCommands longest;
    longest.keep(CommandKind::Curve, dsp_ports::test::kCurveTook);
    longest.keep(CommandKind::Scene, dsp_ports::test::kSceneTook);
    longest.keep(CommandKind::Route, dsp_ports::test::kRouteTook);
    longest.keep(CommandKind::Volume, dsp_ports::test::kVolumeTook);
    longest.keep(CommandKind::Correction, dsp_ports::test::kCorrectionTook);
    longest.keep(CommandKind::Other, dsp_ports::test::kHugeTook);
    sound.snapshot.publishLongest(longest);
    EXPECT_EQ(sound.value(),
        R"({"load":"empty","write":"none","records":"ok",)"
        R"("longest_ms":{"curve":177,"scene":634,"route":366,)"
        R"("volume":12,"correction":123}})");
}

// uses-cert: stamp GOLD 2D7E-1346-4F12-2D67
TEST(SoundHealth, SaysZeroBeforeAnyCommand)
{
    const Sound sound;
    EXPECT_NE(sound.value().find(
        R"("longest_ms":{"curve":0,"scene":0,"route":0,)"
        R"("volume":0,"correction":0})"), std::string::npos);
}

/// The services card keeps the sound whole next to its other parts.
// uses-cert: stamp GOLD 7F99-FE1F-F571-422C
TEST(SoundHealth, FitsInTheServicesGroup)
{
    Sound sound;
    publishEvery(sound.snapshot, dsp_ports::test::kHugeTook);
    const Named stations{
        boot::SectionName::fixed("stations")};
    const Named playback{
        boot::SectionName::fixed("playback")};
    const Named source{
        boot::SectionName::fixed("source")};
    const auto group = boot::GroupHealthSection::make(
        boot::SectionName::fixed("services"),
        std::to_array<const boot::IHealthSection*>(
            {&stations, &playback, &source, &sound.keeper}));
    ASSERT_TRUE(group);
    const auto value = group->renderValue();
    ASSERT_TRUE(value);
    EXPECT_NE(value->text().find(sound.value()), std::string_view::npos);
}

/// The longest the part can be: the longest words and five digit times.
// uses-cert: stamp GOLD 59AE-6899-DE99-6768
TEST(SoundHealth, ItsShareHoldsTheLongestPart)
{
    constexpr std::string_view worst =
        R"("sound":{"load":"newer_version","write":"written",)"
        R"("records":"newer_version","closed_input":"bluetooth",)"
        R"("longest_ms":{"curve":99999,"scene":99999,"route":99999,)"
        R"("volume":99999,"correction":99999}})";
    EXPECT_LE(worst.size(), boot::kSoundPartBytes);
}
