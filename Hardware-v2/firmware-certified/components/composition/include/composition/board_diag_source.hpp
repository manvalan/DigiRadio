// uses-cert: stamp-file GOLD 8C80-3293-41A4-09E7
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
// uses-cert: stamp GOLD B8E5-41A5-512D-CEF9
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
// uses-cert: stamp GOLD ED15-2202-6797-95A2
class BoardDiagSource final : public api::IDiagSource {
public:
    /// Takes the sources; touches nothing.
    // uses-cert: stamp GOLD F787-E6A8-70B5-8B02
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
