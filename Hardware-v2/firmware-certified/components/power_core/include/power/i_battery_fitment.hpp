// uses-cert: stamp-file GOLD C2F8-5A59-3F13-5231
/// @file
/// Port to the person's declaration that a battery is fitted.
#pragma once

#include <cstdint>

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"

namespace power {

/// Whether the person declared a battery on the board.
enum class BatteryFitted : std::uint8_t {
    /// No battery: the charger must not charge.
    No,
    /// A battery: the charger may charge it within the current limit.
    Yes,
};

/// The declared battery. It is No unless a person's command stored Yes.
// uses-cert: stamp GOLD 0C03-E396-71E5-E63F
class IBatteryFitment {
public:
    /// Lets the concrete store release its resources.
    virtual ~IBatteryFitment() = default;

    /// The declaration in force. Changes nothing.
    [[nodiscard]] virtual BatteryFitted fitted() const = 0;

    /// Stores the declaration. Denied unless a person sends the command
    /// over HTTP.
    [[nodiscard]] virtual platform::PlatformStatus set(
        const platform::ExplicitCommand& command, BatteryFitted fitted) = 0;

protected:
    /// Only concrete stores are built; a store is not copied.
    IBatteryFitment() = default;
    IBatteryFitment(const IBatteryFitment&) = delete;
    IBatteryFitment& operator=(const IBatteryFitment&) = delete;
};

}  // namespace power
