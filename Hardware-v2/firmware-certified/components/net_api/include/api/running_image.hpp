// uses-cert: stamp-file GOLD FD53-A71A-DF46-B243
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
// uses-cert: stamp GOLD 7AAC-D668-1A66-443D
struct RunningImageView {
    /// Board the firmware is built for.
    BoardModel board;
    /// Project it was built from.
    ProjectName project;
    /// Its version.
    ImageVersion version;
    /// The digest appended to its image, the one an approval names.
    ImageDigest sha256;
    /// Slot it runs from.
    BootSlot slot;
    /// Whether it is on trial.
    TrialState trial;
    /// The ELF digest of its descriptor. Information only, never the
    /// ground of a consent: another image may carry the same value.
    core::Sha256Digest elfSha256;
};

/// The running image. A read changes nothing.
// uses-cert: stamp GOLD B905-E704-D25D-ACA0
class IRunningImage {
public:
    /// Lets the concrete port release its resources.
    virtual ~IRunningImage() = default;

    /// What runs now.
    [[nodiscard]] virtual std::expected<RunningImageView, PortFailure>
    current() const = 0;
};

}  // namespace api
