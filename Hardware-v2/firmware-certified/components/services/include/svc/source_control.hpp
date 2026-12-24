// uses-cert: stamp-file GOLD 59EC-1256-C402-65EB
/// @file
/// Ports through which the rest of the radio asks for the sound.
#pragma once

#include <expected>

#include "svc/source_ports.hpp"

namespace svc {

/// Asks for a source and says which one is chosen.
// uses-cert: stamp GOLD 0923-2CEE-052A-7084
class ISourceSelect {
public:
    /// Lets the concrete selection release its resources.
    virtual ~ISourceSelect() = default;

    /// Changes the source.
    [[nodiscard]] virtual std::expected<void, SourceError> select(
        AudioSource source) = 0;

    /// The chosen source.
    [[nodiscard]] virtual AudioSource current() const noexcept = 0;

    /// The radio band last selected, FM before any.
    [[nodiscard]] virtual AudioSource lastRadio() const noexcept = 0;
};

/// Silences the radio for a while and brings it back.
// uses-cert: stamp GOLD 4F5D-873C-AADC-5072
class IStandby {
public:
    /// Lets the concrete standby release its resources.
    virtual ~IStandby() = default;

    /// Shuts the output until leave.
    [[nodiscard]] virtual std::expected<void, SourceError> enter() = 0;

    /// Ends standby; nothing happens when not in it.
    [[nodiscard]] virtual std::expected<void, SourceError> leave() = 0;
};

}  // namespace svc
