// uses-cert: stamp-file GOLD 7319-C0FE-3A83-380C
/// @file
/// Route of the trial image that reads and sets the switch of the BLE.
#pragma once

#include <string_view>

#include "ble_maint/ble_trial_switch.hpp"
#include "ble_maint/ephemeral_record.hpp"
#include "ble_maint/password_store.hpp"
#include "boot/ble_status.hpp"
#include "boot/endpoint.hpp"
#include "core/monotonic_clock.hpp"

namespace ble_maint {

/// What the route works with. Every member must outlive the route.
// uses-cert: stamp GOLD 167D-0E44-B33D-864D
struct TrialEndpointParts {
    /// The switch it sets.
    BleTrialSwitch& trial;
    /// The store of the board, to tell whether a password is stored.
    const IPasswordStore& real;
    /// Where the BLE service publishes its state.
    const boot::BleStatusCell& status;
    /// The instant of each change and of each reading.
    const core::IMonotonicClock& clock;
    /// The record of the random password, prepared before On is set.
    EphemeralRecord& ephemeral;
};

/// GET: {"mode":...,"password":"present"|"absent","ble":...}. PUT with
/// {"mode":"normal"|"off"|"on"}: sets the mode and answers the same body;
/// any other body is 400 bad_mode and changes nothing. On prepares the
/// record of the random password first, here on the HTTP task whose stack
/// is sized for PBKDF2 and SRP; when it cannot be built the answer is 500
/// record_failed and the mode stays. Any other method is not served. No
/// answer holds the password or its record.
// uses-cert: stamp GOLD 753E-36FB-B83F-8150
class BleTrialEndpoint final : public boot::IEndpoint {
public:
    /// Works with the given parts.
    explicit BleTrialEndpoint(const TrialEndpointParts& parts) noexcept;

    /// Answers a request of the route.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse change(std::string_view body);
    [[nodiscard]] bool prepareFor(BleTrialMode mode);
    [[nodiscard]] boot::HttpResponse state() const;
    [[nodiscard]] std::string_view passwordName() const;

    TrialEndpointParts parts_;
};

}  // namespace ble_maint
