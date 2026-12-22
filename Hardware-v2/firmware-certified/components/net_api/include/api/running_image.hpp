// uses-cert: stamp-file GOLD AC32-7F65-A985-47FC
/// @file
/// Port to the description of the image that runs.
#pragma once

#include <cstdint>
#include <expected>

#include "api/port_failure.hpp"
#include "api/release_types.hpp"

namespace api {

/// The application slot an image runs from.
enum class BootSlot : std::uint8_t { Ota0, Ota1 };

/// Whether the running image still has to be confirmed.
enum class TrialState : std::uint8_t { Trial, Confirmed };

/// The running image, as the chip describes it.
// uses-cert: stamp GOLD 7BC9-78AB-80B9-250D
struct RunningImageView {
    /// Board the firmware is built for.
    BoardModel board;
    /// Project it was built from.
    ProjectName project;
    /// Its version.
    ImageVersion version;
    /// SHA-256 of its whole image file.
    ImageDigest sha256;
    /// Slot it runs from.
    BootSlot slot;
    /// Whether it is on trial.
    TrialState trial;
};

/// The running image. A read changes nothing.
// uses-cert: stamp GOLD D6F4-C0AA-3C03-10A2
class IRunningImage {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRunningImage() = default;

    /// What runs now.
    [[nodiscard]] virtual std::expected<RunningImageView, PortFailure>
    current() const = 0;
};

}  // namespace api
