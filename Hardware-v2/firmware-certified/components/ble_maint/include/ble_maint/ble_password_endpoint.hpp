// uses-cert: stamp-file GOLD C23A-A41A-53EB-D56F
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
#include "boot/wifi_roaming.hpp"

namespace ble_maint {

/// What the endpoint works with. Every member must outlive the endpoint.
// uses-cert: stamp GOLD 597C-0C0C-BC40-2D1C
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
/// the guard says to wait the password is not even compared. While the flash
/// is busy a password that would be stored is answered "busy" instead. The
/// answers never hold a password.
// uses-cert: stamp GOLD 6B9A-C1B1-AD2E-13FC
class BlePasswordEndpoint final : public boot::IEndpoint {
public:
    /// Works with the given parts; `busy` tells whether the flash is being
    /// written. Both must outlive the endpoint.
    BlePasswordEndpoint(const PasswordEndpointParts& parts,
                        const boot::IOtaState& busy);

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
    const boot::IOtaState& busy_;
};

}  // namespace ble_maint
