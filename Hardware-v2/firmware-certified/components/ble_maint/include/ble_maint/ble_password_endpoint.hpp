// uses-cert: stamp-file GOLD DA01-D74E-8C51-C5BB
/// @file
/// Endpoint that sets or changes the maintenance password over Wi-Fi.
#pragma once

#include <optional>

#include "ble_maint/board_password_writer.hpp"
#include "ble_maint/brute_force_guard.hpp"
#include "ble_maint/password_answer.hpp"
#include "ble_maint/password_check.hpp"
#include "ble_maint/password_endpoint_constants.hpp"
#include "ble_maint/password_record_factory.hpp"
#include "ble_maint/password_request.hpp"
#include "ble_maint/password_set_policy.hpp"
#include "ble_maint/physical_presence.hpp"
#include "ble_maint/password_store.hpp"
#include "core/monotonic_clock.hpp"
#include "boot/endpoint.hpp"

namespace ble_maint {

/// What the endpoint works with. Every member must outlive the endpoint.
// uses-cert: stamp GOLD 642A-03E1-38AF-2C5E
struct PasswordEndpointParts {
    /// Where the record is kept.
    IPasswordStore& store;
    /// Writes the record and the access point secret, both or neither.
    BoardPasswordWriter& writer;
    /// Builds the record of a new password.
    const PasswordRecordFactory& factory;
    /// Compares the current password with the stored one.
    const IPasswordCheck& check;
    /// Counts the wrong current passwords.
    BruteForceGuard& guard;
    /// Tells whether someone is at the board, to replace a corrupt record.
    const PhysicalPresence& presence;
    /// Monotonic clock of the board, for the guard.
    const core::IMonotonicClock& clock;
};

/// On POST, stores the new password when none is stored or when the current
/// one is given right. The new password is the one of the board: it must also
/// be a passphrase of the access point, and it is stored for both.
/// A wrong current password feeds the brute-force guard,
/// and a record that is corrupt or of a newer version is replaced only with
/// someone at the board. While
/// the guard says to wait the password is not even compared. The
/// answers never hold a password.
// uses-cert: stamp GOLD A0DE-199C-2BC6-D91B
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
