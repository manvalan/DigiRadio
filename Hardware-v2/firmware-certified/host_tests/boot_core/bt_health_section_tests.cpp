// uses-cert: stamp-file GOLD 5873-C5AA-6DD3-AC79
/// @file
/// Tests of the health section of the Bluetooth module.
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "api/json_reader.hpp"
#include "boot/bt_health_section.hpp"
#include "boot/health_render.hpp"
#include "boot/health_sections.hpp"
#include "../section_text.hpp"
#include "boot/health_section_constants.hpp"
#include "bt_stream_test_constants.hpp"
#include "shown_text_test_constants.hpp"

namespace {

/// How many times the text appears in the other one.
// uses-cert: stamp GOLD 2AF2-503B-872F-64A4
std::size_t occurrences(std::string_view text, std::string_view part)
{
    std::size_t count = 0;
    for (auto at = text.find(part); at != std::string_view::npos;
         at = text.find(part, at + part.size())) {
        ++count;
    }
    return count;
}

/// The whole answer, app members included, with the given section.
// uses-cert: stamp GOLD 70A3-32E4-34CA-A32B
std::string answerWith(const boot::IHealthSection& section)
{
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    EXPECT_TRUE(sections.has_value());
    return boot::renderHealth(boot::HealthReport{},
                              boot::BuildInfo{"digiradio-v2"},
                              boot::AppIdentity{},
                              sections.value_or(boot::HealthSections{}));
}

/// The stream members while the module told nothing.
constexpr std::string_view kNothingTold =
    R"(,"i2s_rate_hz":null,"a2dp_rate_hz":null,"codec":null,)"
    R"("streaming_before_dsp":false,"discarded_lines":0,)"
    R"("speaker":"unknown","speaker_since_ms":null})";

/// The object, with the members of a stream the module never told.
// uses-cert: stamp GOLD AFA7-0789-217D-9500
std::string withNothingTold(std::string_view value)
{
    return std::string(value.substr(0, value.size() - 1)) +
           std::string(kNothingTold);
}

/// A speaker reading the test sets.
// uses-cert: stamp GOLD 83F7-0FF7-9C9A-21B9
class FakeSpeaker final : public boot::ISpeakerReading {
public:
    /// What the test set.
    // uses-cert: stamp GOLD ADF4-E830-D201-021B
    boot::SpeakerReading reading() const noexcept override { return told; }

    /// What it reports.
    boot::SpeakerReading told{
        boot::SpeakerListening::Unknown,
        core::Instant<core::ms>{core::Delay<core::ms>{0}}};
};

}  // namespace

/// The member is called "bt".
// uses-cert: stamp GOLD 5727-117D-0E32-7728
TEST(BtHealthSectionTest, IsNamedBt)
{
    const boot::BtStatusCell cell;
    const FakeSpeaker speaker;

    const boot::BtHealthSection section{cell, speaker};

    EXPECT_EQ(section.name().text(), "bt");
}

/// The "bt" member of every status.
constexpr auto kSections =
    std::to_array<std::pair<boot::BtStatus, const char*>>({
        {boot::BtStatus::NotStarted, R"({"status":"not_started"})"},
        {boot::BtStatus::AnalogOff, R"({"status":"analog_off"})"},
        {boot::BtStatus::Resetting, R"({"status":"resetting"})"},
        {boot::BtStatus::WaitingModule, R"({"status":"waiting"})"},
        {boot::BtStatus::WaitingDsp, R"({"status":"waiting_dsp"})"},
        {boot::BtStatus::Configuring, R"({"status":"configuring"})"},
        {boot::BtStatus::Ready, R"({"status":"ready"})"},
        {boot::BtStatus::NoAnswer, R"({"status":"no_answer"})"},
        {boot::BtStatus::SettingsNotPersisted,
         R"({"status":"settings_not_persisted"})"},
        {boot::BtStatus::SettingsRefused, R"({"status":"settings_refused"})"},
        {boot::BtStatus::RoleUnsupported, R"({"status":"role_unsupported"})"},
        {boot::BtStatus::Stopped, R"({"status":"stopped"})"}});

/// Each state is written as an object with its name.
// uses-cert: stamp GOLD CABE-35FF-1D8F-B2D8
TEST(BtHealthSectionTest, WritesEachStatusByName)
{
    boot::BtStatusCell cell;
    const FakeSpeaker speaker;
    const boot::BtHealthSection section{cell, speaker};

    for (const auto& [status, value] : kSections) {
        cell.set(status);
        EXPECT_EQ(boot_test::textOf(section.renderValue()),
                  withNothingTold(value));
    }
}

/// The whole answer is valid JSON and has "bt" exactly once.
// uses-cert: stamp GOLD FDB6-01CC-E684-1C36
TEST(BtHealthSectionTest, AnswerHasBtOnce)
{
    boot::BtStatusCell cell;
    cell.set(boot::BtStatus::Ready);
    const FakeSpeaker speaker;
    const boot::BtHealthSection section{cell, speaker};

    const std::string json = answerWith(section);

    EXPECT_EQ(occurrences(json, R"("bt":)"), 1U) << json;
    const std::string member =
        R"("bt":)" + withNothingTold(R"({"status":"ready"})");
    EXPECT_EQ(occurrences(json, member), 1U) << json;
    EXPECT_TRUE(api::JsonReader::parse(json).has_value()) << json;
}

/// The version the module told is written beside the status.
// uses-cert: stamp GOLD 6174-42F7-558C-6836
TEST(BtHealthSectionTest, WritesTheFirmwareOnceTold)
{
    boot::BtStatusCell cell;
    const FakeSpeaker speaker;
    const boot::BtHealthSection section{cell, speaker};

    cell.reportFirmware("FSC-BT1058,V2.1.2,1");
    cell.set(boot::BtStatus::Ready);

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              withNothingTold(
                  R"({"status":"ready","fw":"FSC-BT1058,V2.1.2,1"})"));
}


/// The longest texts of the module, all of characters JSON would escape,
/// leave the card whole and within its limit.
// uses-cert: stamp GOLD 15EF-B375-7461-B190
TEST(BtHealthSectionTest, TheLongestStrangeTextsKeepTheCard)
{
    boot::BtStatusCell cell;
    const FakeSpeaker speaker;
    const boot::BtHealthSection section{cell, speaker};

    cell.reportFirmware(std::string(boot_test::kLongTold, '\x01'));
    cell.reportProfileBefore(std::string(boot_test::kLongTold, '\\'));
    const boot::SampleRate rate{boot_test::kI2sRate};
    const boot::SampleRate link{boot_test::kA2dpRate};
    cell.reportStream({{rate, link, boot::A2dpCodec::Aac},
                       boot::BtEarlyStream::Seen,
                       boot_test::kDiscardedLines});
    cell.set(boot::BtStatus::NoAnswer);

    const auto value = boot_test::textOf(section.renderValue());
    ASSERT_TRUE(value.has_value());
    EXPECT_LE(value->size(), boot::kMaxHealthSectionBytes) << *value;
    EXPECT_EQ(value->find("\\u00"), std::string::npos) << *value;
}

/// The format the module told is written by name and number.
// uses-cert: stamp GOLD ACDA-6792-CCAF-C31F
TEST(BtHealthSectionTest, WritesTheStreamTold)
{
    boot::BtStatusCell cell;
    const FakeSpeaker speaker;
    const boot::BtHealthSection section{cell, speaker};
    const boot::SampleRate rate{boot_test::kI2sRate};
    const boot::SampleRate link{boot_test::kA2dpRate};

    cell.reportStream({{rate, link, boot::A2dpCodec::Sbc},
                       boot::BtEarlyStream::Seen});

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"status":"not_started","i2s_rate_hz":48000,)"
              R"("a2dp_rate_hz":44100,"codec":"sbc",)"
              R"("streaming_before_dsp":true,"discarded_lines":0,)"
              R"("speaker":"unknown","speaker_since_ms":null})");
}

/// AAC is written by its name; a rate never told stays null.
// uses-cert: stamp GOLD D454-4D8D-E3D9-F041
TEST(BtHealthSectionTest, WritesAacAndNullForWhatIsNotKnown)
{
    boot::BtStatusCell cell;
    const FakeSpeaker speaker;
    const boot::BtHealthSection section{cell, speaker};

    cell.reportStream({{{}, {}, boot::A2dpCodec::Aac}, {}});

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"status":"not_started","i2s_rate_hz":null,)"
              R"("a2dp_rate_hz":null,"codec":"aac",)"
              R"("streaming_before_dsp":false,"discarded_lines":0,)"
              R"("speaker":"unknown","speaker_since_ms":null})");
}

/// The lines dropped as not valid are counted on the card.
// uses-cert: stamp GOLD BFB9-AC84-F164-A2EA
TEST(BtHealthSectionTest, WritesTheCountOfDroppedLines)
{
    boot::BtStatusCell cell;
    const FakeSpeaker speaker;
    const boot::BtHealthSection section{cell, speaker};

    cell.reportStream({{}, {}, boot_test::kDiscardedLines});

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"status":"not_started","i2s_rate_hz":null,)"
              R"("a2dp_rate_hz":null,"codec":null,)"
              R"("streaming_before_dsp":false,"discarded_lines":7,)"
              R"("speaker":"unknown","speaker_since_ms":null})");
}

/// Each known state of the speaker with its name on the card.
constexpr auto kSpeakerNames =
    std::to_array<std::pair<boot::SpeakerListening, const char*>>(
        {{boot::SpeakerListening::NoSpeaker, "none"},
         {boot::SpeakerListening::Linked, "linked"},
         {boot::SpeakerListening::Listening, "listening"},
         {boot::SpeakerListening::Paused, "paused"}});

/// Whether the card ends with this speaker, changed at the test instant.
// uses-cert: stamp GOLD 42F6-B277-EC1B-4A6D
void expectSpeaker(const boot::IHealthSection& section, const char* name)
{
    const std::string tail = std::string(R"("speaker":")") + name +
                             R"(","speaker_since_ms":123456})";
    const std::string value =
        boot_test::textOf(section.renderValue()).value_or("");
    EXPECT_NE(value.find(tail), std::string::npos) << value;
}

/// Each state of the speaker is written by name, with its instant; Unknown
/// has no instant.
// uses-cert: stamp GOLD 07E0-173B-FBCB-F10D
TEST(BtHealthSectionTest, WritesTheSpeakerAndSinceWhen)
{
    const boot::BtStatusCell cell;
    FakeSpeaker speaker;
    const boot::BtHealthSection section{cell, speaker};
    const core::Instant<core::ms> since{
        core::Delay<core::ms>{boot_test::kSpeakerSinceMs}};

    for (const auto& [state, name] : kSpeakerNames) {
        speaker.told = {state, since};
        expectSpeaker(section, name);
    }
}
