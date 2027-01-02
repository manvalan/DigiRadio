// uses-cert: stamp-file GOLD AE8B-8EF3-60A3-BFC0
/// @file
/// Host tests of the "access" health member: which records the board holds,
/// never what they say.

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "ble_maint/access_health_section.hpp"
#include "boot/health_section_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "password_endpoint_rig.hpp"

namespace {

using boot::ApSecretError;
using boot::CredError;

/// Plainly fake values.
constexpr char kFakeSecret[] = "fake-first-value-1";
constexpr char kFakeName[] = "fake-net-name";

/// The window of a board that never opened it, as the member ends.
constexpr char kClosedWindow[] =
    ",\"ble_window\":{\"window\":\"closed\",\"why\":\"stable\","
    "\"cycles\":0}}";

/// Saved network that the test sets.
// uses-cert: stamp GOLD CA43-B287-E866-3053
class SavedNetwork final : public boot::IWifiCredentialSource {
public:
    /// Nothing is saved while the error holds.
    std::optional<CredError> error = CredError::SsidMissing;

    /// The saved network, or why there is none.
    // uses-cert: stamp GOLD CA9D-A991-F4E6-DB83
    [[nodiscard]] std::expected<boot::WifiCredentials, CredError> read()
        const override
    {
        if (error) {
            return std::unexpected(*error);
        }
        return boot::WifiCredentials::create(kFakeName, kFakeSecret);
    }
};

/// An empty board with the section over its records.
// uses-cert: stamp GOLD D788-ECBC-5903-E759
class AccessHealthTest : public ::testing::Test {
protected:
    /// The text of the member.
    // uses-cert: stamp GOLD 9617-FB51-D00B-E84E
    [[nodiscard]] std::string value() const
    {
        const auto rendered = section_.renderValue();
        return rendered ? std::string(rendered->text()) : std::string();
    }

    ble_maint_test::PasswordRig rig_;
    SavedNetwork production_;
    SavedNetwork safeCopy_;
    ble_maint::BleWindowCell window_;
    ble_maint::AccessHealthSection section_{
        ble_maint::AccessRecords{rig_.store, rig_.board.apSecret, production_,
                                 safeCopy_},
        window_};
};

// uses-cert: stamp GOLD 471C-3287-D422-D08A
TEST_F(AccessHealthTest, IsNamedAccess)
{
    EXPECT_EQ(section_.name().text(), "access");
}

// uses-cert: stamp GOLD 4B72-9DD1-673C-1D4A
TEST_F(AccessHealthTest, AnEmptyBoardHasNothing)
{
    EXPECT_EQ(value(),
              "{\"ble_password\":false,\"ap_secret\":false,"
              "\"wifi_saved_production\":false,"
              "\"wifi_saved_safe_copy\":false" +
                  std::string(kClosedWindow));
}

/// Each record is told alone, and no value of it is written.
// uses-cert: stamp GOLD 86D2-7AF3-B46D-399F
TEST_F(AccessHealthTest, AFullBoardHasAllFourAndShowsNoValue)
{
    rig_.installPassword(kFakeSecret);
    rig_.board.apSecret.held = kFakeSecret;
    production_.error.reset();
    safeCopy_.error.reset();

    const std::string text = value();

    EXPECT_EQ(text,
              "{\"ble_password\":true,\"ap_secret\":true,"
              "\"wifi_saved_production\":true,"
              "\"wifi_saved_safe_copy\":true" +
                  std::string(kClosedWindow));
    EXPECT_EQ(text.find(kFakeSecret), std::string::npos);
    EXPECT_EQ(text.find(kFakeName), std::string::npos);
}

/// A record that cannot be used is not there.
// uses-cert: stamp GOLD 7E18-E932-9D02-8F4C
TEST_F(AccessHealthTest, AnUnusableRecordIsFalse)
{
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    rig_.board.apSecret.held = "short";
    production_.error = CredError::SsidTooLong;
    safeCopy_.error = CredError::PassphraseMissing;

    EXPECT_EQ(value(),
              "{\"ble_password\":false,\"ap_secret\":false,"
              "\"wifi_saved_production\":false,"
              "\"wifi_saved_safe_copy\":false" +
                  std::string(kClosedWindow));
}

/// A store that cannot be read is neither there nor missing.
// uses-cert: stamp GOLD A848-648F-D8DA-D38D
TEST_F(AccessHealthTest, AnUnreadableStoreIsNull)
{
    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    rig_.board.apSecret.script.readFailure = ApSecretError::StoreUnavailable;
    production_.error = CredError::StoreUnavailable;
    safeCopy_.error = CredError::StoreUnavailable;

    EXPECT_EQ(value(),
              "{\"ble_password\":null,\"ap_secret\":null,"
              "\"wifi_saved_production\":null,"
              "\"wifi_saved_safe_copy\":null" +
                  std::string(kClosedWindow));
}

/// The window is shown open with its reason and its openings.
// uses-cert: stamp GOLD AE57-E1A7-9A14-1C59
TEST_F(AccessHealthTest, TheWindowIsShownWithItsReasonAndOpenings)
{
    window_.publish(ble_maint::WindowReport{
        ble_maint::WindowDecision{ble_maint::WindowState::Open,
                                  ble_maint::BleWindowReason::Session},
        2});

    EXPECT_NE(value().find("\"ble_window\":{\"window\":\"open\","
                           "\"why\":\"session\",\"cycles\":2}"),
              std::string::npos);
}

/// Every reason has its name, in the order of the reasons.
// uses-cert: stamp GOLD 961A-75B1-E944-B6BD
TEST_F(AccessHealthTest, EveryReasonHasItsName)
{
    using ble_maint::BleWindowReason;
    const auto reasons = std::to_array<BleWindowReason>(
        {BleWindowReason::NoAddress, BleWindowReason::Unstable,
         BleWindowReason::AfterBoot, BleWindowReason::Session,
         BleWindowReason::Stable});
    const auto names = std::to_array<std::string>(
        {"no_address", "unstable", "after_boot", "session", "stable"});
    for (std::size_t index = 0; index < reasons.size(); ++index) {
        window_.publish(ble_maint::WindowReport{
            ble_maint::WindowDecision{ble_maint::WindowState::Closed,
                                      reasons.at(index)},
            0});
        EXPECT_NE(value().find("\"why\":\"" + names.at(index) + "\""),
                  std::string::npos)
            << names.at(index);
    }
}

/// The longest member, every record there and the most openings, fits in a
/// section.
// uses-cert: stamp GOLD A78A-E478-AB4C-C576
TEST_F(AccessHealthTest, TheLongestMemberFits)
{
    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    window_.publish(ble_maint::WindowReport{
        ble_maint::WindowDecision{ble_maint::WindowState::Closed,
                                  ble_maint::BleWindowReason::NoAddress},
        std::numeric_limits<std::uint32_t>::max()});

    EXPECT_TRUE(section_.renderValue().has_value());
    EXPECT_LE(value().size(), boot::kMaxHealthSectionBytes);
}

}  // namespace
