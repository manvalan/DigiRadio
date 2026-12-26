// uses-cert: stamp-file GOLD B386-5ED6-5DDA-6B21
/// @file
/// Where the installation of the recovery image is, shared between the task
/// that installs and the health card.
#pragma once

#include <cstdint>
#include <mutex>
#include <optional>
#include <string_view>

namespace boot {

/// Where an installation is. In the record of a try that has not ended,
/// Verified says the slot is untouched and Erasing that it was touched.
/// Restoring and Retrying are never recorded.
enum class InstallStage : std::uint8_t {
    /// Nothing started.
    Idle,
    /// The image is being downloaded.
    Fetching,
    /// The downloaded image passed every check.
    Verified,
    /// The slot is being erased.
    Erasing,
    /// The image is being written after its first sector.
    Writing,
    /// The first sector is being written.
    Sealing,
    /// The slot is being read back.
    Checking,
    /// The slot read back right; the record says so next.
    Recording,
    /// The slot holds the image.
    Done,
    /// Every try failed; the slot holds what it held before.
    Failed,
    /// The old image is being written back after the last try.
    Restoring,
    /// The slot is touched: another try comes after a wait.
    Retrying
};

/// What the card says the recovery slot holds.
enum class CardSlot : std::uint8_t {
    /// Not read yet.
    Unknown,
    /// No image.
    Empty,
    /// A production image.
    Production,
    /// The recovery image.
    Safe
};

/// The word of the card for a stage.
[[nodiscard]] std::string_view nameOf(InstallStage stage) noexcept;

/// The word of the card for a slot.
[[nodiscard]] std::string_view nameOf(CardSlot slot) noexcept;

/// The three members of the card. The refusal is a constant of the program.
// uses-cert: stamp GOLD 8423-2702-C1F8-0FEE
struct InstallStatus {
    /// The stage of the installation.
    InstallStage stage = InstallStage::Idle;
    /// Why the last move stopped, if it did.
    std::optional<std::string_view> last;
    /// What the recovery slot holds.
    CardSlot slot = CardSlot::Unknown;

    /// Whether the slot holds a safe image to boot: never from the first
    /// erase until it reads back right. No value while the installer has
    /// neither touched nor read it.
    [[nodiscard]] std::optional<bool> safeImageStands() const noexcept;

    /// Whether the installer is changing the slot: from the first erase
    /// until it reads back right, the old image going back included. Not
    /// while it waits for another try.
    [[nodiscard]] bool isRewritingSlot() const noexcept;
};

/// The status, written by the installer task and read by the HTTP task.
// uses-cert: stamp GOLD FD92-EF2F-3D37-7C13
class InstallStatusCell {
public:
    /// Publishes where the installation is.
    void set(const InstallStatus& status);

    /// The status last published.
    [[nodiscard]] InstallStatus get() const;

    /// Whether the slot holds a safe image, as the installer says once it
    /// has touched it: false until it reads it back. No value while it has
    /// not touched the slot, so what was read of it before still counts.
    [[nodiscard]] std::optional<bool> standingSinceTouched() const;

private:
    mutable std::mutex mutex_;
    InstallStatus status_;
    /// True from the first status that left the slot in doubt.
    bool touched_ = false;
};

}  // namespace boot
