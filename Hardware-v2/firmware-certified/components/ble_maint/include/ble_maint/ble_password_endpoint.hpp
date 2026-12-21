// uses-cert: stamp-file GOLD 3565-21F1-C205-8A09
/// @file
/// Endpoint that sets or changes the maintenance password over Wi-Fi.
#pragma once

#include <optional>

#include "ble_maint/brute_force_guard.hpp"
#include "ble_maint/password_answer.hpp"
#include "ble_maint/password_check.hpp"
#include "ble_maint/password_endpoint_constants.hpp"
#include "ble_maint/password_record_factory.hpp"
#include "ble_maint/password_request.hpp"
#include "ble_maint/password_set_policy.hpp"
#include "ble_maint/password_store.hpp"
#include "boot/clock.hpp"
#include "boot/endpoint.hpp"

namespace ble_maint {

/// What the endpoint works with. Every member must outlive the endpoint.
// uses-cert: stamp GOLD 0228-2617-1736-E510
struct PasswordEndpointParts {
    /// Where the record is kept.
    IPasswordStore& store;
    /// Builds the record of a new password.
    const PasswordRecordFactory& factory;
    /// Compares the current password with the stored one.
    const IPasswordCheck& check;
    /// Counts the wrong current passwords.
    BruteForceGuard& guard;
    /// Uptime of the board, for the guard.
    const boot::IClock& clock;
};

/// On POST, stores the new password when none is stored or when the current
/// one is given right. A wrong current password feeds the brute-force guard,
/// and while the guard says to wait the password is not even compared. The
/// answers never hold a password.
// uses-cert: stamp GOLD DB4F-DA21-74D3-5412
class BlePasswordEndpoint final : public boot::IEndpoint {
public:
    /// Works with the given parts.
    explicit BlePasswordEndpoint(const PasswordEndpointParts& parts);

    /// Answers a request to set or change the password.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    [[nodiscard]] boot::HttpResponse change(const PasswordRequest& request);
    [[nodiscard]] boot::HttpResponse decide(
        const PasswordRequest& request,
        const std::optional<PasswordRecord>& stored);
    [[nodiscard]] boot::HttpResponse verdict(
        const PasswordRequest& request,
        const std::optional<PasswordRecord>& stored);
    [[nodiscard]] boot::HttpResponse storePassword(
        const MaintenancePassword& password);

    PasswordEndpointParts parts_;
    PasswordSetPolicy policy_;
};

}  // namespace ble_maint
