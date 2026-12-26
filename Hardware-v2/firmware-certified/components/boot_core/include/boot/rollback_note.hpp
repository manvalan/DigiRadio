// uses-cert: stamp-file GOLD 32EC-E38C-981B-16E5
/// @file
/// The note of a rollback nobody noted: the bootloader discards a trial
/// image by itself, and the image booted next tells it once.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "boot/reset_history.hpp"
#include "boot/safe_switch.hpp"
#include "core/ids.hpp"

namespace boot {

/// The image of the other slot that was rolled back from.
// uses-cert: stamp GOLD 21D5-4EFA-C60A-EA1C
class IRolledBackImage {
public:
    /// Lets the concrete reader release its resources.
    virtual ~IRolledBackImage() = default;

    /// Its digest, when the other slot is aborted or invalid.
    [[nodiscard]] virtual std::optional<core::Sha256Digest> rolledBack()
        const = 0;
};

/// Whether the rollback of an image was already dealt with.
enum class RollbackNoted : std::uint8_t { No, Yes };

/// Persistent memory of the last rolled back image dealt with.
// uses-cert: stamp GOLD 61F5-D9C7-A8B2-85C3
class IRollbackSeen {
public:
    /// Lets the concrete memory release its resources.
    virtual ~IRollbackSeen() = default;

    /// Yes for the recorded image, or why it could not be read.
    [[nodiscard]] virtual std::expected<RollbackNoted, HistoryError> read(
        const core::Sha256Digest& image) const noexcept = 0;

    /// Writes durably that this image is dealt with.
    [[nodiscard]] virtual std::expected<void, HistoryError> record(
        const core::Sha256Digest& image) noexcept = 0;
};

/// What the rollback is noted with. All must outlive the call.
// uses-cert: stamp GOLD 4C21-4CD3-96AD-6D1F
struct RollbackParts {
    /// The rolled back image of the other slot.
    const IRolledBackImage& other;
    /// Keeps the note to one for each such image.
    IRollbackSeen& seen;
    /// The note of the last switch.
    ISafeSwitchNote& note;
};

/// Notes Rollback once for each rolled back image, unless the note already
/// tells it. A memory that cannot be read writes nothing; a note that cannot
/// be written is tried again at the next boot.
void noteRollback(RollbackParts parts);

}  // namespace boot
