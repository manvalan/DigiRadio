// uses-cert: stamp-file GOLD 173D-DAE3-BA3A-C866
/// @file
/// The RadioText, from groups 2A and 2B.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "radio/broadcast_text.hpp"
#include "radio/rds_group.hpp"
#include "radio/rt_buffer.hpp"

namespace radio {

/// Whether the group began another text.
enum class RtChange : std::uint8_t { None, Restarted };

/// Version and A/B flag of the text on air.
// uses-cert: stamp GOLD 0069-EDC2-C347-9B57
struct RtLayout {
    /// Characters per segment: 4 (2A) or 2 (2B).
    std::size_t width = 0;
    /// The A/B flag bit of block B.
    std::uint16_t flag = 0;

    /// Same layout.
    [[nodiscard]] bool operator==(const RtLayout&) const noexcept = default;
};

/// Puts the text together. A change of the A/B flag clears it (IEC 62106).
// uses-cert: stamp GOLD 5692-5DE9-BF35-0B40
class RtAssembler {
public:
    /// Takes the segment of a type 2 group; other groups are ignored.
    RtChange apply(const RdsGroup& group) noexcept;

    /// The last whole text.
    [[nodiscard]] std::optional<RadioText> text() const noexcept;

    /// The characters of that text as on air, where the RT+ tags count.
    [[nodiscard]] std::span<const std::byte> raw() const noexcept;

    /// Forgets the station.
    void reset() noexcept;

private:
    /// Whether this layout ends the text being received.
    [[nodiscard]] RtChange changeTo(const RtLayout& layout) const noexcept;

    /// Clears the text when the layout changes.
    void adopt(const RtLayout& layout) noexcept;

    /// Publishes the text when it is whole.
    void publish() noexcept;

    RtBuffer buffer_;
    std::optional<RtLayout> layout_;
    std::optional<RadioText> text_;
    std::size_t length_ = 0;
};

}  // namespace radio
