// uses-cert: stamp-file GOLD 6926-95FF-C861-FF28
/// @file
/// Which sources of sound can be listened to: the one rule of the product.
#pragma once

#include <cstdint>

#include "svc/audio_source.hpp"
#include "svc/source_constants.hpp"

namespace svc {

/// Whether a source can be listened to, and if not why.
enum class Selectability : std::uint8_t {
    Selectable,
    /// The role of the Bluetooth module leaves no sound to play.
    RoleForbids,
};

/// Tells which sources can be listened to. Any task may ask: it never waits.
// uses-cert: stamp GOLD 3F44-E197-BA50-24D8
class ISourceSelectability {
public:
    /// Lets the concrete rule release its resources.
    virtual ~ISourceSelectability() = default;

    /// The source as a choice of the listener.
    [[nodiscard]] virtual Selectability of(
        AudioSource source) const noexcept = 0;
};

/// Bluetooth is a source only when the module receives sound.
// uses-cert: stamp GOLD 1E4D-AA19-5747-30BD
class RoleSelectability final : public ISourceSelectability {
public:
    /// The rule of a module with that role.
    // uses-cert: stamp GOLD 03F1-E10E-2703-569A
    constexpr explicit RoleSelectability(BluetoothRole role) noexcept
        : role_(role) {}

    [[nodiscard]] Selectability of(AudioSource source) const noexcept override;

private:
    BluetoothRole role_;
};

/// The rule of this product, shared by all who ask: it holds no state.
inline constexpr RoleSelectability kRoleSelectability{kBluetoothRole};

}  // namespace svc
