// uses-cert: stamp-file GOLD 98F2-20B5-34AE-6E94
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
// uses-cert: stamp GOLD D18A-74D6-21FC-C2AE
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
