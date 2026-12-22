// uses-cert: stamp-file GOLD F229-8A07-D73B-BE3D
/// @file
/// Wi-Fi station: start once, configure, join; the link is sampled by tick.

#include "boot_shell/wifi_station.hpp"

#include <cstdint>
#include <expected>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

namespace {

/// Error every failed station command turns into on connect.
// uses-cert: stamp GOLD E5D3-C5EA-9D07-84B3
boot::BootError connectFailed(EspCode code) noexcept
{
    static_cast<void>(code);
    return boot::BootError::ConnectFailed;
}

}  // namespace

// uses-cert: stamp GOLD 0EC5-1DBC-DC45-9063
WifiStation::WifiStation(IEspWifiApi& api, boot::CredentialChooser& chooser,
                         boot::WifiStatusCell& status) noexcept
    : api_(api), chooser_(chooser), status_(status)
{
}

// uses-cert: stamp GOLD 4EAE-096C-875B-4541
std::expected<void, boot::BootError> WifiStation::connect(
    const boot::WifiCredentials& credentials)
{
    return ensureStarted()
        .and_then([&] { return applyCredentials(credentials); })
        .and_then([this] {
            return api_.join().transform_error(connectFailed).transform(
                [this] { phase_ = Phase::JustJoined; });
        });
}

// uses-cert: stamp GOLD C56B-1CAA-F631-609B
bool WifiStation::isConnected() const
{
    return !api_.ipAddress().empty();
}

// uses-cert: stamp GOLD 0ED0-63D7-6A6E-AB5F
std::string WifiStation::ipAddress() const
{
    return api_.ipAddress();
}

// uses-cert: stamp GOLD 7A14-631C-2DD1-0F34
void WifiStation::tick(core::Instant<core::ms> now)
{
    if (phase_ == Phase::NotJoined) {
        return;
    }
    chooser_.refresh();
    if (chooser_.change() == boot::CredentialsChange::Changed) {
        radio_ = RadioState::Started;
    }
    if (isConnected()) {
        if (phase_ != Phase::Online) {
            chooser_.observe(boot::AttemptOutcome::Joined);
        }
        policy_.recordSuccess();
        phase_ = Phase::Online;
        return;
    }
    advance(now);
}

/// A link that is not up moves the station along: the first sample starts
/// the grace, a lost link arms the first retry, and the grace or a retry act
/// once they are due.
// uses-cert: stamp GOLD BCB1-BB52-795F-4B13
void WifiStation::advance(core::Instant<core::ms> now)
{
    switch (phase_) {
    case Phase::JustJoined:
        nextJoin_ = now + boot::kWifiFirstJoinGrace;
        phase_ = Phase::Grace;
        break;
    case Phase::Online:
        armRetry(now);
        break;
    case Phase::NotJoined:
        break;
    default:
        retryIfDue(now);
        break;
    }
}

// uses-cert: stamp GOLD A554-A5B8-216E-2E5F
std::expected<void, boot::BootError> WifiStation::ensureStarted()
{
    if (radio_ != RadioState::NotStarted) {
        return {};
    }
    return api_.startStation()
        .transform_error(connectFailed)
        .and_then([this] {
            return api_.setTxPowerQuarterDbm(boot::kWifiTxPowerQuarterDbm)
                .transform_error(connectFailed);
        })
        .transform([this] { radio_ = RadioState::Started; });
}

// uses-cert: stamp GOLD 23A2-B926-B40A-19AC
std::expected<void, boot::BootError> WifiStation::applyCredentials(
    const boot::WifiCredentials& credentials)
{
    return api_
        .configure(credentials.ssid(), credentials.password().reveal())
        .transform_error(connectFailed)
        .transform([this] {
            radio_ = RadioState::Configured;
            status_.publishOrigin(chooser_.origin());
        });
}

/// The first wait of a lost link counts from the sample that saw it lost.
// uses-cert: stamp GOLD 24B5-85DD-5BDA-3E0A
void WifiStation::armRetry(core::Instant<core::ms> now)
{
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
    phase_ = Phase::Waiting;
}

/// The grace of the first join and every retry end in a failed attempt. A
/// refused join is not an error here: the next wait comes, then the next
/// join, and the confirm policy never confirms an image without a link.
// uses-cert: stamp GOLD 3566-7EBD-514F-96CB
void WifiStation::retryIfDue(core::Instant<core::ms> now)
{
    if (now < nextJoin_) {
        return;
    }
    if (phase_ != Phase::Waiting) {
        noteFailure();
    }
    if (phase_ == Phase::Grace) {
        armRetry(now);
        return;
    }
    joinAgain();
    phase_ = Phase::Retrying;
    nextJoin_ = now + policy_.nextDelay();
    policy_.recordFailure();
}

/// A join only counts against the store whose credentials the driver holds.
// uses-cert: stamp GOLD 87E8-4735-C884-8C18
void WifiStation::noteFailure()
{
    if (radio_ != RadioState::Configured) {
        return;
    }
    chooser_.observe(boot::AttemptOutcome::Failed);
    if (chooser_.change() == boot::CredentialsChange::Changed) {
        radio_ = RadioState::Started;
    }
}

/// Credentials the driver refuses are given again at the next retry, and no
/// join is made with the old ones.
// uses-cert: stamp GOLD 6566-4C80-7954-DEBD
void WifiStation::joinAgain()
{
    if (radio_ != RadioState::Configured) {
        const auto credentials = chooser_.read();
        if (!credentials || !applyCredentials(*credentials)) {
            return;
        }
    }
    static_cast<void>(api_.join());
}

}  // namespace boot_shell
