// uses-cert: stamp-file GOLD BEE7-CD9C-B704-478C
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

namespace {

/// How many times the text appears in the other one.
// uses-cert: stamp GOLD 08C1-C9FE-E652-BE01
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
// uses-cert: stamp GOLD F631-2C37-6A80-EEA2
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

}  // namespace

/// The member is called "bt".
// uses-cert: stamp GOLD 16B1-8342-4B37-7E48
TEST(BtHealthSectionTest, IsNamedBt)
{
    const boot::BtStatusCell cell;

    EXPECT_EQ(boot::BtHealthSection{cell}.name().text(), "bt");
}

/// Each state is written as an object with its name.
// uses-cert: stamp GOLD 3AA4-EA45-4408-5300
TEST(BtHealthSectionTest, WritesEachStatusByName)
{
    using boot::BtStatus;
    const auto expected = std::to_array<std::pair<BtStatus, const char*>>({
        {BtStatus::NotStarted, R"({"status":"not_started"})"},
        {BtStatus::AnalogOff, R"({"status":"analog_off"})"},
        {BtStatus::Resetting, R"({"status":"resetting"})"},
        {BtStatus::WaitingModule, R"({"status":"waiting"})"},
        {BtStatus::Configuring, R"({"status":"configuring"})"},
        {BtStatus::Ready, R"({"status":"ready"})"},
        {BtStatus::NoAnswer, R"({"status":"no_answer"})"},
        {BtStatus::SettingsNotPersisted,
         R"({"status":"settings_not_persisted"})"},
        {BtStatus::SettingsRefused, R"({"status":"settings_refused"})"},
        {BtStatus::RoleUnsupported, R"({"status":"role_unsupported"})"},
        {BtStatus::Stopped, R"({"status":"stopped"})"}});
    boot::BtStatusCell cell;
    const boot::BtHealthSection section{cell};

    for (const auto& [status, value] : expected) {
        cell.set(status);
        EXPECT_EQ(boot_test::textOf(section.renderValue()), value);
    }
}

/// The whole answer is valid JSON and has "bt" exactly once.
// uses-cert: stamp GOLD 3C98-CA18-2BF1-04A0
TEST(BtHealthSectionTest, AnswerHasBtOnce)
{
    boot::BtStatusCell cell;
    cell.set(boot::BtStatus::Ready);
    const boot::BtHealthSection section{cell};

    const std::string json = answerWith(section);

    EXPECT_EQ(occurrences(json, R"("bt":)"), 1U) << json;
    EXPECT_EQ(occurrences(json, R"("bt":{"status":"ready"})"), 1U) << json;
    EXPECT_TRUE(api::JsonReader::parse(json).has_value()) << json;
}

/// The version the module told is written beside the status.
// uses-cert: stamp GOLD 8451-6A67-2EA9-4A68
TEST(BtHealthSectionTest, WritesTheFirmwareOnceTold)
{
    boot::BtStatusCell cell;
    const boot::BtHealthSection section{cell};

    cell.reportFirmware("FSC-BT1058,V2.1.2,1");
    cell.set(boot::BtStatus::Ready);

    EXPECT_EQ(boot_test::textOf(section.renderValue()),
              R"({"status":"ready","fw":"FSC-BT1058,V2.1.2,1"})");
}

