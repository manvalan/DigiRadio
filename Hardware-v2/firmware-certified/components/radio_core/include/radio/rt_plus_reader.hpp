// uses-cert: stamp-file GOLD 044F-B5B2-B225-963C
/// @file
/// RadioText Plus: the announcement in 3A and the tags.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include "radio/rds_constants.hpp"
#include "radio/rds_group.hpp"
#include "radio/rt_plus_item.hpp"

namespace radio {

/// One tag: what it is and which characters of the text.
// uses-cert: stamp GOLD 9474-4794-B59C-DF7D
struct RtPlusTag {
    /// Content type.
    std::uint8_t content = 0;
    /// First character.
    std::size_t start = 0;
    /// Characters.
    std::size_t length = 0;
};

/// Keeps the tags of the running item. Only clean blocks are taken.
// uses-cert: stamp GOLD 4099-CE32-9E6C-DDAB
class RtPlusReader {
public:
    /// Takes the 3A announcement and the groups it names.
    void apply(const RdsGroup& group) noexcept;

    /// Title and artist cut from these characters of the RadioText.
    [[nodiscard]] RtPlusItem item(
        std::span<const std::byte> radioText) const noexcept;

    /// The text was replaced: the tags are of the old one.
    void invalidate() noexcept;

    /// Forgets the station.
    void reset() noexcept;

private:
    /// Keeps the group that the announcement names for RT+.
    void announce(const RdsGroup& group) noexcept;

    /// Keeps the tags of an RT+ group.
    void keep(const RdsGroup& group) noexcept;

    std::optional<RdsGroupCode> carrier_;
    std::array<RtPlusTag, kRtPlusTagCount> tags_{};
    bool running_ = false;
};

}  // namespace radio
