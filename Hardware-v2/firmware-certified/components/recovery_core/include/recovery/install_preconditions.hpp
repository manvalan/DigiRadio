// uses-cert: stamp-file GOLD 3DF9-BD16-9F32-E25A
/// @file
/// The conditions an installation needs, as a pure function.
#pragma once

#include <expected>
#include <optional>

#include "core/ids.hpp"
#include "recovery/board_facts.hpp"
#include "recovery/install_record.hpp"
#include "recovery/install_refusal.hpp"

namespace recovery {

/// Everything the conditions are judged on.
// uses-cert: stamp GOLD A5D9-907E-7401-A3EB
struct InstallInputs {
    /// The board now.
    BoardFacts board;
    /// The digest of the image to install.
    core::Sha256Digest wanted;
    /// What is remembered of the last installation, if anything.
    std::optional<InstallRecord> record;
    /// The digest of the slot, over the length of the image, if known.
    std::optional<core::Sha256Digest> slotDigest;
};

/// Says whether an installation may start.
// uses-cert: stamp GOLD 69AE-F424-3744-1920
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
};

}  // namespace recovery
