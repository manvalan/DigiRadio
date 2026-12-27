// uses-cert: stamp-file GOLD E7AB-1341-5154-BC59
/// @file
/// Ports through which the rest of the radio asks for the sound.
#pragma once

#include <expected>

#include "svc/chosen_source.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// Asks for a source and says which one is chosen.
// uses-cert: stamp GOLD 2482-6279-E422-5410
class ISourceSelect : public IChosenSource {
public:
    /// Changes the source.
    [[nodiscard]] virtual std::expected<void, SourceError> select(
        AudioSource source) = 0;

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
