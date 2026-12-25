// uses-cert: stamp-file GOLD 2FB6-72F8-F895-8D1E
/// @file
/// Host tests of the "access" health member: which records the board holds,
/// never what they say.

#include <expected>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "ble_maint/access_health_section.hpp"
#include "boot/wifi_credentials.hpp"
#include "password_endpoint_rig.hpp"

namespace {

using boot::ApSecretError;
using boot::CredError;

/// Plainly fake values.
constexpr char kFakeSecret[] = "fake-first-value-1";
constexpr char kFakeName[] = "fake-net-name";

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
// uses-cert: stamp GOLD 6CF8-9F6C-0297-7864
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
    ble_maint::AccessHealthSection section_{ble_maint::AccessRecords{
        rig_.store, rig_.board.apSecret, production_, safeCopy_}};
};

// uses-cert: stamp GOLD 471C-3287-D422-D08A
TEST_F(AccessHealthTest, IsNamedAccess)
{
    EXPECT_EQ(section_.name().text(), "access");
}

// uses-cert: stamp GOLD F7B0-F2D4-7627-97C6
TEST_F(AccessHealthTest, AnEmptyBoardHasNothing)
{
    EXPECT_EQ(value(),
              "{\"ble_password\":false,\"ap_secret\":false,"
              "\"wifi_saved_production\":false,"
              "\"wifi_saved_safe_copy\":false}");
}

/// Each record is told alone, and no value of it is written.
// uses-cert: stamp GOLD 05A3-748F-977F-FAF7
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
              "\"wifi_saved_safe_copy\":true}");
    EXPECT_EQ(text.find(kFakeSecret), std::string::npos);
    EXPECT_EQ(text.find(kFakeName), std::string::npos);
}

/// A record that cannot be used is not there.
// uses-cert: stamp GOLD 6563-E29E-7BCC-A0C7
TEST_F(AccessHealthTest, AnUnusableRecordIsFalse)
{
    rig_.store.failLoadWith(ble_maint::StoreError::Corrupt);
    rig_.board.apSecret.held = "short";
    production_.error = CredError::SsidTooLong;
    safeCopy_.error = CredError::PassphraseMissing;

    EXPECT_EQ(value(),
              "{\"ble_password\":false,\"ap_secret\":false,"
              "\"wifi_saved_production\":false,"
              "\"wifi_saved_safe_copy\":false}");
}

/// A store that cannot be read is neither there nor missing.
// uses-cert: stamp GOLD 9B4A-5148-1C43-1510
TEST_F(AccessHealthTest, AnUnreadableStoreIsNull)
{
    rig_.store.failLoadWith(ble_maint::StoreError::ReadFailed);
    rig_.board.apSecret.script.readFailure = ApSecretError::StoreUnavailable;
    production_.error = CredError::StoreUnavailable;
    safeCopy_.error = CredError::StoreUnavailable;

    EXPECT_EQ(value(),
              "{\"ble_password\":null,\"ap_secret\":null,"
              "\"wifi_saved_production\":null,"
              "\"wifi_saved_safe_copy\":null}");
}

}  // namespace
