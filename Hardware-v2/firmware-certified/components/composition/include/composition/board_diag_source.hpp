// uses-cert: stamp-file GOLD BBE5-A9A6-FD5E-8EEB
/// @file
/// What GET /api/diag reports in this image: the identifier, the boot
/// checks and the peripheral checks.
#pragma once

#include <expected>

#include "api/diag_source.hpp"
#include "boot/self_test_source.hpp"
#include "boot/app_identity.hpp"
#include "composition/peripheral_diagnostics.hpp"

namespace composition {

/// The sources the report is read from. All outlive the source.
// uses-cert: stamp GOLD F96C-776F-CEE1-7903
struct DiagSources {
    /// The boot self-test.
    const boot::ISelfTestSource& selfTest;
    /// The peripheral checks, once the start built their registry.
    const PeripheralDiagnostics& peripherals;
    /// The identity, with the identifier the start read.
    const boot::IAppIdentitySource& identity;
};

/// The diagnostics of the board: the identifier, the boot checks, then the
/// peripheral checks, which exist once the start built their registry. The
/// firmware and system figures are not composed in this image and are left
/// empty, which the report allows. It only reads.
// uses-cert: stamp GOLD BC0A-8773-B22A-89F4
class BoardDiagSource final : public api::IDiagSource {
public:
    /// Takes the sources; touches nothing.
    // uses-cert: stamp GOLD 7F87-DA31-7DCE-6F71
    explicit BoardDiagSource(const DiagSources& sources) noexcept
        : sources_{sources}
    {
    }

    /// The report now: every check is there, NotRun when it did not run.
    [[nodiscard]] std::expected<api::DiagReport, api::PortFailure>
    diagnostics() const override;

private:
    DiagSources sources_;
};

}  // namespace composition
