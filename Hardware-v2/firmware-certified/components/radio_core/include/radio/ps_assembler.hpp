// uses-cert: stamp-file GOLD 999D-077A-F667-DBB5
/// @file
/// The programme service name, from groups 0A and 0B.
#pragma once

#include <array>
#include <bitset>
#include <cstddef>
#include <optional>
#include <span>

#include "radio/broadcast_text.hpp"
#include "radio/rds_group.hpp"

namespace radio {

/// Puts the name together from two-character segments. A segment counts
/// once it arrived twice alike; a different one starts the name over, so a
/// scrolling name is never published mixed.
// uses-cert: stamp GOLD 81D8-0303-0B95-4761
class PsAssembler {
public:
    /// Takes the segment of a type 0 group; other groups are ignored.
    void apply(const RdsGroup& group) noexcept;

    /// The last whole name that was not blank.
    [[nodiscard]] std::optional<PsName> name() const noexcept;

    /// Forgets the station.
    void reset() noexcept;

private:
    /// One read of one segment.
    void offer(std::size_t segment, RdsWord characters) noexcept;

    /// The two bytes of a segment of the last read.
    [[nodiscard]] std::span<std::byte, 2> at(std::size_t segment) noexcept;

    /// The segment arrived twice alike.
    void confirm(std::size_t segment) noexcept;

    /// Publishes the confirmed characters when they are a name.
    void publish() noexcept;

    std::array<std::byte, kPsCharacters> candidate_{};
    std::array<std::byte, kPsCharacters> confirmed_{};
    std::bitset<kPsSegments> seen_;
    std::bitset<kPsSegments> ok_;
    std::optional<PsName> name_;
};

}  // namespace radio
