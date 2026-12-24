// uses-cert: stamp-file GOLD EF15-6F51-FA85-AE58
/// @file
/// Identity of the board with the boot state of each chip, taken from the
/// checks of the diagnostics.
#pragma once

#include "boot/app_identity.hpp"
#include "composition/app_identity_cache.hpp"
#include "composition/peripheral_diagnostics.hpp"

namespace composition {

/// The recorded identity, with each chip Verified only while its check of
/// the registry is Passed: "radio" for the Si4684, "dsp" for the ADAU1452
/// and "bt" for the BT1058. Anything else, a stale pass or a missing check
/// included, is NotVerified. A read asks the checks for their cached
/// readings, so it changes nothing and reaches no bus.
// uses-cert: stamp GOLD CA46-0CD1-CACC-0080
class ChipIdentitySource final : public boot::IAppIdentitySource {
public:
    /// Takes the source of everything but the chips; it outlives this one.
    explicit ChipIdentitySource(
        const boot::IAppIdentitySource& recorded) noexcept;

    /// Reads the checks of these diagnostics from now on; they outlive this
    /// object. Driver before any task reads the identity.
    void bind(const PeripheralDiagnostics& peripherals) noexcept;

    /// The recorded identity with the chips of this instant.
    [[nodiscard]] boot::AppIdentity identity() const override;

private:
    /// The chips of this instant; all NotVerified without a registry.
    [[nodiscard]] boot::ChipStates chips() const;

    const boot::IAppIdentitySource& recorded_;
    const PeripheralDiagnostics* peripherals_ = nullptr;
};

/// The identity of the board for the health card: the cache the start writes
/// and the source that adds the chips to it.
// uses-cert: stamp GOLD 818B-AAD9-0A34-1863
struct HealthIdentity {
    /// Starts with the running image, no identifier and no diagnostics.
    explicit HealthIdentity(boot::ImageIdentity image) noexcept;

    /// The image and the identifier, as the start recorded them.
    AppIdentityCache cache;
    /// What the health route reads.
    ChipIdentitySource source{cache};
};

}  // namespace composition
