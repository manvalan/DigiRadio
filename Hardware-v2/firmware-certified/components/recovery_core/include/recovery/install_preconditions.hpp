// uses-cert: stamp-file GOLD 1930-4CD2-E9B1-0BFE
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
// uses-cert: stamp GOLD 2F7D-595C-F59D-75A0
class InstallPreconditions {
public:
    /// Nothing, or the first condition that does not hold.
    [[nodiscard]] static std::expected<void, InstallRefusal> check(
        const InstallInputs& inputs) noexcept;

private:
    using Verdict = std::expected<void, InstallRefusal>;

    [[nodiscard]] static Verdict checkImage(const BoardFacts& board) noexcept;
    [[nodiscard]] static Verdict checkQuiet(const BoardFacts& board) noexcept;
    [[nodiscard]] static Verdict checkMeans(const BoardFacts& board) noexcept;
    [[nodiscard]] static Verdict checkHistory(
        const InstallInputs& inputs) noexcept;
};

}  // namespace recovery
