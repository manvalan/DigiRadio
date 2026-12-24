// uses-cert: stamp-file GOLD 3AD1-CB41-C11F-437F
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
#include "bt_stream_test_constants.hpp"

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
    R"("streaming_before_dsp":false,"discarded_lines":0})";

/// The object, with the members of a stream the module never told.
// uses-cert: stamp GOLD AFA7-0789-217D-9500
std::string withNothingTold(std::string_view value)
{
    return std::string(value.substr(0, value.size() - 1)) +
           std::string(kNothingTold);
}

}  // namespace

/// The member is called "bt".
// uses-cert: stamp GOLD F8F6-372F-5ED5-BF39
TEST(BtHealthSectionTest, IsNamedBt)
{
    const boot::BtStatusCell cell;

    EXPECT_EQ(boot::BtHealthSection{cell}.name().text(), "bt");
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
// uses-cert: stamp GOLD 9731-5044-5A85-5C74
TEST(BtHealthSectionTest, WritesEachStatusByName)
{
    boot::BtStatusCell cell;
    const boot::BtHealthSection section{cell};

    for (const auto& [status, value] : kSections) {
        cell.set(status);
        EXPECT_EQ(boot_test::textOf(section.renderValue()),
                  withNothingTold(value));
    }
}

/// The whole answer is valid JSON and has "bt" exactly once.
// uses-cert: stamp GOLD F9D5-CEA1-96E1-25E5
TEST(BtHealthSectionTest, AnswerHasBtOnce)
{
    boot::BtStatusCell cell;
    cell.set(boot::BtStatus::Ready);
    const boot::BtHealthSection section{cell};

    const std::string json = answerWith(section);

    EXPECT_EQ(occurrences(json, R"("bt":)"), 1U) << json;
    const std::string member =
        R"("bt":)" + withNothingTold(R"({"status":"ready"})");
    EXPECT_EQ(occurrences(json, member), 1U) << json;
    EXPECT_TRUE(api::JsonReader::parse(json).has_value()) << json;
}

/// The version the module told is written beside the status.
// uses-cert: stamp GOLD F4D8-6FC1-6E94-8847
TEST(BtHealthSectionTest, WritesTheFirmwareOnceTold)
{
    boot::BtStatusCell cell;
    const boot::BtHealthSection section{cell};

    cell.reportFirmware("FSC-BT1058,V2.1.2,1");
    cell.set(boot::BtStatus::Ready);

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              withNothingTold(
                  R"({"status":"ready","fw":"FSC-BT1058,V2.1.2,1"})"));
}


/// The format the module told is written by name and number.
// uses-cert: stamp GOLD 399C-6332-7764-2E48
TEST(BtHealthSectionTest, WritesTheStreamTold)
{
    boot::BtStatusCell cell;
    const boot::BtHealthSection section{cell};
    const boot::SampleRate rate{boot_test::kI2sRate};
    const boot::SampleRate link{boot_test::kA2dpRate};

    cell.reportStream({{rate, link, boot::A2dpCodec::Sbc},
                       boot::BtEarlyStream::Seen});

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"status":"not_started","i2s_rate_hz":48000,)"
              R"("a2dp_rate_hz":44100,"codec":"sbc",)"
              R"("streaming_before_dsp":true,"discarded_lines":0})");
}

/// AAC is written by its name; a rate never told stays null.
// uses-cert: stamp GOLD 88E1-2C04-F6D1-6013
TEST(BtHealthSectionTest, WritesAacAndNullForWhatIsNotKnown)
{
    boot::BtStatusCell cell;
    const boot::BtHealthSection section{cell};

    cell.reportStream({{{}, {}, boot::A2dpCodec::Aac}, {}});

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"status":"not_started","i2s_rate_hz":null,)"
              R"("a2dp_rate_hz":null,"codec":"aac",)"
              R"("streaming_before_dsp":false,"discarded_lines":0})");
}

/// The lines dropped as not valid are counted on the card.
// uses-cert: stamp GOLD 88D1-45BF-0E6C-26DB
TEST(BtHealthSectionTest, WritesTheCountOfDroppedLines)
{
    boot::BtStatusCell cell;
    const boot::BtHealthSection section{cell};

    cell.reportStream({{}, {}, boot_test::kDiscardedLines});

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"status":"not_started","i2s_rate_hz":null,)"
              R"("a2dp_rate_hz":null,"codec":null,)"
              R"("streaming_before_dsp":false,"discarded_lines":7})");
}
