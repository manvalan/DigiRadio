// uses-cert: stamp-file GOLD E624-58C0-B2D1-AE7E
/// @file
/// Read-only port that tells which input the chip has. It belongs beside the
/// other source ports of the services (svc), which do not declare it yet.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/source_ports.hpp"

namespace dsp_ports {

/// Input the chip has now. FM and DAB share the tuner, so this is not an
/// svc::AudioSource.
enum class RoutedInput : std::uint8_t { Tuner, Bluetooth, Beep, Esp32 };

/// Who knows the routed input.
// uses-cert: stamp GOLD ECD3-6D46-6CF2-4128
class IRoutedSource {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRoutedSource() = default;

    /// The input of the chip: AnalogOff without the supply, RouteFailed
    /// while it is not known for any other reason. It changes nothing.
    [[nodiscard]] virtual std::expected<RoutedInput, svc::SourceError>
    routedInput() const = 0;
};

}  // namespace dsp_ports
