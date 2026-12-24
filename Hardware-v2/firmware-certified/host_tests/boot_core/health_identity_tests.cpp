// uses-cert: stamp-file GOLD 1357-5CD8-0D8C-6AFE
/// @file
/// Contract of the health card with the app: HealthResponse of the iOS
/// client, decoded with a JSON reader.

#include <string>
#include <type_traits>

#include <gtest/gtest.h>

#include "api/json_reader.hpp"
#include "boot/boot_confirm_policy.hpp"
#include "boot/boot_constants.hpp"
#include "boot/health_endpoint.hpp"
#include "boot/health_render.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "identity_test_constants.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// The confirm decision takes the health values, the self-test and the
/// evidence and nothing else: the health card and its status are not among
/// its inputs. A pointer to member has no default arguments, so the list is
/// the whole one.
static_assert(std::is_invocable_r_v<
              boot::ConfirmDecision,
              decltype(&boot::BootConfirmPolicy::evaluate),
              const boot::BootConfirmPolicy &, const boot::HealthSnapshot &,
              const boot::SelfTestReport &,
              const boot::ConfirmEvidence &>);

/// Firmware name of the sample build.
constexpr char kSampleFirmware[] = "digiradio-v2";

/// A source that answers the identity the test chose.
// uses-cert: stamp GOLD 4D0E-488E-1457-2F11
class FakeIdentitySource final : public boot::IAppIdentitySource {
public:
    /// Identity answered by the read; nothing read until the test says so.
    boot::AppIdentity current;

    /// The chosen identity.
    // uses-cert: stamp GOLD FF4E-F59F-9B87-3107
    [[nodiscard]] boot::AppIdentity identity() const override
    {
        return current;
    }
};

/// The health endpoint with an identity source.
// uses-cert: stamp GOLD FBB4-7EEE-CC45-80CD
class HealthIdentityTest : public ::testing::Test {
protected:
    fakes::FakeHealthSource health;
    FakeIdentitySource identity;
    boot::HealthEndpoint endpoint{
        health, boot::BuildInfo{kSampleFirmware}, identity};

    /// The body of the answer to a GET of the health.
    // uses-cert: stamp GOLD 482E-70A0-6F9E-ECB2
    std::string answer()
    {
        return endpoint.handle({boot::HttpMethod::Get, "/api/health", {}})
            .body;
    }

    /// The card decoded; it views the body, which must outlive it.
    // uses-cert: stamp GOLD 7EC4-C6FA-3FFA-A59C
    static api::JsonObject decode(const std::string &body)
    {
        const auto parsed = api::JsonReader::parse(body);
        EXPECT_TRUE(parsed.has_value()) << body;
        return parsed.value_or(api::JsonObject{{}});
    }

    /// The flag of one chip; a missing or mistyped flag fails the test.
    // uses-cert: stamp GOLD 9F5C-71C9-3094-2BBC
    bool chip(const std::string &name)
    {
        const std::string body = answer();
        const auto chips = decode(body).object("chips");
        EXPECT_TRUE(chips.has_value());
        const auto flag = chips->boolean(name);
        EXPECT_TRUE(flag.has_value()) << name;
        return flag.value_or(false);
    }

    /// The five chip members, in the order si4684, adau1701, adau1452,
    /// bt1035, bt1058, as one digit each.
    // uses-cert: stamp GOLD D642-D578-0546-72BB
    std::string chipDigits()
    {
        std::string digits;
        for (const char *name :
             {"si4684", "adau1701", "adau1452", "bt1035", "bt1058"}) {
            digits += chip(name) ? '1' : '0';
        }
        return digits;
    }
};

/// Every member HealthResponse requires is there with its type, and the
/// app's probe accepts the status.
// uses-cert: stamp GOLD 4F33-6C39-5AA1-AD35
TEST_F(HealthIdentityTest, HasEveryMemberTheAppRequires)
{
    identity.current.eui64 = boot_test::kSampleEui;
    identity.current.image = {boot_test::kSampleVersion,
                              boot_test::kSampleSha};

    const std::string body = answer();
    const auto decoded = decode(body);

    EXPECT_EQ(decoded.text("status"), "ok");
    EXPECT_EQ(decoded.text("fw"), boot_test::kSampleFw);
    EXPECT_EQ(decoded.text("serialNumber"), boot_test::kSampleSerial);
    EXPECT_EQ(decoded.text("eui64"), boot_test::kSampleEuiText);
    EXPECT_TRUE(decoded.object("chips").has_value());
}

/// An identity that was not read gives the legacy serial word and empty
/// eui64 and fw: nothing is made up.
// uses-cert: stamp GOLD 33BD-C335-5C18-E0F5
TEST_F(HealthIdentityTest, UnreadIdentityIsNeverMadeUp)
{
    const std::string body = answer();

    const auto decoded = decode(body);
    EXPECT_EQ(decoded.text("serialNumber"), boot_test::kUnreadSerial);
    EXPECT_EQ(decoded.text("eui64"), "");
    EXPECT_EQ(decoded.text("fw"), "");
}

/// A blank EEPROM gives the legacy unknown serial and no eui64.
// uses-cert: stamp GOLD 784F-9F1C-98DD-E87A
TEST_F(HealthIdentityTest, BlankEuiGivesUnknownSerial)
{
    identity.current.eui64 = boot_test::kErasedEui;

    const std::string body = answer();

    const auto decoded = decode(body);
    EXPECT_EQ(decoded.text("serialNumber"), boot_test::kUnreadSerial);
    EXPECT_EQ(decoded.text("eui64"), "");
}

/// "status":"ok" says that HTTP answers, not that the board is well: the
/// card of a board the policy rejects says it too.
// uses-cert: stamp GOLD ED53-C516-71FF-1257
TEST_F(HealthIdentityTest, StatusOkIsNotABoardVerdict)
{
    boot::HealthReport report{};
    report.snapshot = {at(boot_test::kOneHourMs), true, true, true,
                       boot::HistoryHealth::Ok};
    health.setReport(report);
    const boot::BootConfirmPolicy policy{boot::kConfirmAnalogWindow};

    const std::string body = answer();

    EXPECT_EQ(decode(body).text("status"), "ok");
    EXPECT_EQ(policy.evaluate(report.snapshot, fixtures::passedReport(),
                              boot::ConfirmEvidence{
                                  boot::kConfirmAnalogWindow,
                                  boot::ConfirmConsent::Granted,
                                  boot::ConsentScope::Trial,
                                  boot::StableWrite::Recorded}),
              boot::ConfirmDecision::Reject);
}

/// No chip is reported as started until its service verified it.
// uses-cert: stamp GOLD 9A1D-6910-BACD-F808
TEST_F(HealthIdentityTest, ChipsAreFalseByDefault)
{
    EXPECT_EQ(chipDigits(), "00000");
}

/// The legacy names are aliases of the real chips.
// uses-cert: stamp GOLD E21A-715F-36D5-2A40
TEST_F(HealthIdentityTest, LegacyNamesEqualTheRealChips)
{
    identity.current.chips.adau1452 = boot::ChipState::Verified;
    EXPECT_EQ(chipDigits(), "01100");

    identity.current.chips = {};
    identity.current.chips.bt1058 = boot::ChipState::Verified;
    EXPECT_EQ(chipDigits(), "00011");

    identity.current.chips = {};
    identity.current.chips.si4684 = boot::ChipState::Verified;
    EXPECT_EQ(chipDigits(), "10000");
}

/// The members the card already had are unchanged and come first.
// uses-cert: stamp GOLD 637B-4AC6-C984-0E39
TEST_F(HealthIdentityTest, KeepsTheCertifiedCardUnchanged)
{
    const std::string plain = boot::renderHealth(
        health.report(), boot::BuildInfo{kSampleFirmware});

    EXPECT_EQ(answer().find(plain.substr(0, plain.size() - 1)), 0U);
}

/// Another method gets no health card.
// uses-cert: stamp GOLD A846-71A4-EB6C-D44D
TEST_F(HealthIdentityTest, PostIsNotServed)
{
    const auto response =
        endpoint.handle({boot::HttpMethod::Post, "/api/health", {}});

    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
}

}  // namespace
