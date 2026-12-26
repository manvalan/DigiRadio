// uses-cert: stamp-file GOLD 789E-8C0A-ACB1-33C1
/// @file
/// Host tests of the Wi-Fi settings endpoint: valid credentials are stored,
/// anything else changes nothing, and no answer repeats what was sent.

#include <cstddef>
#include <expected>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "ble_maint/wifi_set_endpoint.hpp"
#include "boot/wifi_credential_sink.hpp"

namespace {

using boot::HttpStatus;

/// Plainly fake values.
constexpr char kSsid[] = "test-ssid";
constexpr char kPassphrase[] = "fake-pass-for-tests";
constexpr char kShortPassphrase[] = "short";
/// As long as a hex key; the last character is not hexadecimal.
constexpr char kNotHexKey[] =
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdeg";

/// What the fake sink saw.
// uses-cert: stamp GOLD 44EC-48FF-1D7B-3CE2
struct SinkLog {
    /// Saves that were asked for.
    std::size_t saves = 0;
    /// Network name of the last save.
    std::string ssid;
};

/// Sink that logs what it is given and can fail on demand.
// uses-cert: stamp GOLD 778D-A101-ED4A-1873
class FakeSink final : public boot::IWifiCredentialSink {
public:
    /// Writes what it saw in the log, which must outlive the fake.
    // uses-cert: stamp GOLD 0CBE-EFD6-B97A-1937
    explicit FakeSink(SinkLog& log) : log_(log) {}

    /// Makes every later save fail.
    // uses-cert: stamp GOLD 3544-588A-55CA-656C
    void fail() { failing_ = true; }

    /// Logs the save, or fails.
    // uses-cert: stamp GOLD 89D8-C65B-3D5C-748B
    std::expected<void, boot::CredError> save(
        const boot::WifiCredentials& credentials) override
    {
        if (failing_) {
            return std::unexpected(boot::CredError::StoreUnavailable);
        }
        ++log_.saves;
        log_.ssid = std::string(credentials.ssid());
        return {};
    }

private:
    SinkLog& log_;
    bool failing_ = false;
};

/// A flash that nothing is writing.
// uses-cert: stamp GOLD FD57-2E74-4F38-4B4F
class IdleFlash final : public boot::IOtaState {
public:
    /// Never busy.
    // uses-cert: stamp GOLD 5B6D-D906-7994-6EE2
    bool inProgress() const override { return false; }
};

/// A request body with the two values.
// uses-cert: stamp GOLD F40E-D135-55F0-19C0
std::string bodyOf(const std::string& ssid, const std::string& pass)
{
    return "{\"ssid\":\"" + ssid + "\",\"password\":\"" + pass + "\"}";
}

/// A POST with the body.
// uses-cert: stamp GOLD CC04-E38B-924B-30A1
boot::HttpRequest postOf(const std::string& body)
{
    return boot::HttpRequest{boot::HttpMethod::Post, {}, body};
}

/// Fixture: the endpoint over a fake sink.
// uses-cert: stamp GOLD 1E75-A1B2-1B9D-644F
class WifiSetFixture : public ::testing::Test {
protected:
    SinkLog log_;
    FakeSink sink_{log_};
    IdleFlash flash_;
    ble_maint::WifiSetEndpoint endpoint_{sink_, flash_};
};

}  // namespace

/// Valid credentials are stored and the answer says so.
// uses-cert: stamp GOLD 5DDC-73D3-1444-B736
TEST_F(WifiSetFixture, ValidCredentialsAreStored)
{
    const auto response = endpoint_.handle(postOf(bodyOf(kSsid, kPassphrase)));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(log_.saves, 1U);
    EXPECT_EQ(log_.ssid, kSsid);
}

/// A body that is not a request, a missing key or a value the rules refuse is
/// a bad request, and nothing is stored.
// uses-cert: stamp GOLD 0B73-1941-7E04-ECA6
TEST_F(WifiSetFixture, BadRequestsStoreNothing)
{
    EXPECT_EQ(endpoint_.handle(postOf("not json")).status,
              HttpStatus::BadRequest);
    EXPECT_EQ(endpoint_.handle(postOf("{\"ssid\":\"x\"}")).status,
              HttpStatus::BadRequest);
    EXPECT_EQ(endpoint_.handle(postOf("{\"password\":\"x\"}")).status,
              HttpStatus::BadRequest);
    EXPECT_EQ(endpoint_.handle(postOf(bodyOf(kSsid, kShortPassphrase))).status,
              HttpStatus::BadRequest);
    EXPECT_EQ(log_.saves, 0U);
}

/// A text as long as a hex key that is not one is refused before any write.
// uses-cert: stamp GOLD 7B54-F4F2-77E3-DA33
TEST_F(WifiSetFixture, AKeyLongTextThatIsNotHexStoresNothing)
{
    const auto response = endpoint_.handle(postOf(bodyOf(kSsid, kNotHexKey)));

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(log_.saves, 0U);
}

/// A store that fails is an internal error.
// uses-cert: stamp GOLD 8BF2-4872-6D0A-AB75
TEST_F(WifiSetFixture, FailedSaveIsAnInternalError)
{
    sink_.fail();

    const auto response = endpoint_.handle(postOf(bodyOf(kSsid, kPassphrase)));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
}

/// Only POST is served.
// uses-cert: stamp GOLD A2E0-00CB-0ABC-9557
TEST_F(WifiSetFixture, GetIsNotServed)
{
    const auto response = endpoint_.handle(
        boot::HttpRequest{boot::HttpMethod::Get, {}, {}});

    EXPECT_EQ(response.status, HttpStatus::NotFound);
}

/// No answer repeats the network name or the passphrase.
// uses-cert: stamp GOLD 09EC-2CFC-D897-3592
TEST_F(WifiSetFixture, NoAnswerRepeatsTheValues)
{
    const std::string answers =
        endpoint_.handle(postOf(bodyOf(kSsid, kPassphrase))).body +
        endpoint_.handle(postOf(bodyOf(kSsid, kShortPassphrase))).body;

    EXPECT_EQ(answers.find(kSsid), std::string::npos);
    EXPECT_EQ(answers.find(kPassphrase), std::string::npos);
    EXPECT_EQ(answers.find(kShortPassphrase), std::string::npos);
}

/// A PUT stores nothing.
// uses-cert: stamp GOLD C6C7-72D4-BD78-C8CD
TEST_F(WifiSetFixture, PutIsNotServed)
{
    const auto response = endpoint_.handle(boot::HttpRequest{
        boot::HttpMethod::Put, {}, bodyOf(kSsid, kPassphrase)});

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(log_.saves, 0U);
}
