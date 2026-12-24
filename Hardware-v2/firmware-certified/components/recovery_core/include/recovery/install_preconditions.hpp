// uses-cert: stamp-file GOLD D444-AF25-2C64-AC61
/// @file
/// The conditions an installation needs, as a pure function.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "core/ids.hpp"
#include "recovery/board_facts.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"

namespace recovery {

/// Whether the slot still holds an image of before the tries. An empty slot
/// is Touched: the tries of a touched slot never end.
enum class SlotState : std::uint8_t { Intact, Touched };

/// Everything the conditions are judged on.
// uses-cert: stamp GOLD 3E80-F045-501F-3394
struct InstallInputs {
    /// The board now.
    BoardFacts board;
    /// The digest of the image to install.
    core::Sha256Digest wanted;
    /// What is remembered of the last installation, if anything.
    std::optional<InstallRecord> record;
    /// The digest of the slot, over the length of the image, if known.
    std::optional<core::Sha256Digest> slotDigest;
    /// What the tries have left of the slot.
    SlotState state = SlotState::Intact;
};

/// Says whether an installation may start.
// uses-cert: stamp GOLD 948B-6F52-4342-D95B
class InstallPreconditions {
public:
    /// Nothing, or the first condition that does not hold.
    [[nodiscard]] static std::expected<void, InstallRefusal> check(
        const InstallInputs& inputs) noexcept;

    /// The conditions of the board alone, which cost no read of the flash.
    [[nodiscard]] static std::expected<void, InstallRefusal> checkBoard(
        const BoardFacts& board) noexcept;

private:
    using Verdict = std::expected<void, InstallRefusal>;

    [[nodiscard]] static Verdict checkImage(const BoardFacts& board) noexcept;
    [[nodiscard]] static Verdict checkQuiet(const BoardFacts& board) noexcept;
    [[nodiscard]] static Verdict checkMeans(const BoardFacts& board) noexcept;
    [[nodiscard]] static Verdict checkHistory(
        const InstallInputs& inputs) noexcept;
    [[nodiscard]] static Verdict checkTries(
        const InstallInputs& inputs) noexcept;
};

}  // namespace recovery
