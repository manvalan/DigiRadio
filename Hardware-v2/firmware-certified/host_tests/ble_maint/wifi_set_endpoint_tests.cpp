// uses-cert: stamp-file GOLD 6997-7D69-B605-868B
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
// uses-cert: stamp GOLD BC33-6846-1491-972A
struct SinkLog {
    /// Saves that were asked for.
    std::size_t saves = 0;
    /// Network name of the last save.
    std::string ssid;
};

/// Sink that logs what it is given and can fail on demand.
// uses-cert: stamp GOLD 0487-6B5A-E205-10B1
class FakeSink final : public boot::IWifiCredentialSink {
public:
    /// Writes what it saw in the log, which must outlive the fake.
    // uses-cert: stamp GOLD 6A1A-2A3D-D283-0C57
    explicit FakeSink(SinkLog& log) : log_(log) {}

    /// Makes every later save fail.
    // uses-cert: stamp GOLD 692C-9231-4CB7-3ECF
    void fail() { failing_ = true; }

    /// Logs the save, or fails.
    // uses-cert: stamp GOLD 6947-D76E-4424-7827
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

/// A request body with the two values.
// uses-cert: stamp GOLD 2218-F3B8-153C-767F
std::string bodyOf(const std::string& ssid, const std::string& pass)
{
    return "{\"ssid\":\"" + ssid + "\",\"password\":\"" + pass + "\"}";
}

/// A POST with the body.
// uses-cert: stamp GOLD A961-9A93-1FF0-AFC3
boot::HttpRequest postOf(const std::string& body)
{
    return boot::HttpRequest{boot::HttpMethod::Post, {}, body};
}

/// Fixture: the endpoint over a fake sink.
// uses-cert: stamp GOLD FA4F-0551-B901-229B
class WifiSetFixture : public ::testing::Test {
protected:
    SinkLog log_;
    FakeSink sink_{log_};
    ble_maint::WifiSetEndpoint endpoint_{sink_};
};

}  // namespace

/// Valid credentials are stored and the answer says so.
// uses-cert: stamp GOLD 7A71-DDC8-6EE2-B167
TEST_F(WifiSetFixture, ValidCredentialsAreStored)
{
    const auto response = endpoint_.handle(postOf(bodyOf(kSsid, kPassphrase)));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(log_.saves, 1U);
    EXPECT_EQ(log_.ssid, kSsid);
}

/// A body that is not a request, a missing key or a value the rules refuse is
/// a bad request, and nothing is stored.
// uses-cert: stamp GOLD 03D3-2D19-B362-6B47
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
// uses-cert: stamp GOLD AE28-2C87-CC80-7AE5
TEST_F(WifiSetFixture, AKeyLongTextThatIsNotHexStoresNothing)
{
    const auto response = endpoint_.handle(postOf(bodyOf(kSsid, kNotHexKey)));

    EXPECT_EQ(response.status, HttpStatus::BadRequest);
    EXPECT_EQ(log_.saves, 0U);
}

/// A store that fails is an internal error.
// uses-cert: stamp GOLD A510-F6AA-ABDE-1FB9
TEST_F(WifiSetFixture, FailedSaveIsAnInternalError)
{
    sink_.fail();

    const auto response = endpoint_.handle(postOf(bodyOf(kSsid, kPassphrase)));

    EXPECT_EQ(response.status, HttpStatus::InternalError);
}

/// Only POST is served.
// uses-cert: stamp GOLD 3A69-90B1-E5DC-973B
TEST_F(WifiSetFixture, GetIsNotServed)
{
    const auto response = endpoint_.handle(
        boot::HttpRequest{boot::HttpMethod::Get, {}, {}});

    EXPECT_EQ(response.status, HttpStatus::NotFound);
}

/// No answer repeats the network name or the passphrase.
// uses-cert: stamp GOLD 85A0-7B21-1A68-48FE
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
// uses-cert: stamp GOLD 9292-833E-436A-3747
TEST_F(WifiSetFixture, PutIsNotServed)
{
    const auto response = endpoint_.handle(boot::HttpRequest{
        boot::HttpMethod::Put, {}, bodyOf(kSsid, kPassphrase)});

    EXPECT_EQ(response.status, HttpStatus::NotFound);
    EXPECT_EQ(log_.saves, 0U);
}
