// uses-cert: stamp-file GOLD A7F5-FA1E-66BB-82F5
/// @file
/// Which segments of the body of one MOT object are there.
#pragma once

#include <bitset>
#include <cstddef>
#include <optional>

#include "core/quantity.hpp"
#include "radio/mot_header.hpp"
#include "radio/msc_group.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Whether every byte of an object has arrived.
enum class ObjectProgress : std::uint8_t { Partial, Complete };

/// How the body is split, as far as the segments told.
// uses-cert: stamp GOLD 42CA-487B-9C92-BD3E
struct SegmentLayout {
    /// Size of every segment but the last.
    std::optional<std::size_t> size{};
    /// Number of the last one.
    std::optional<std::size_t> last{};
};

/// One object being received: segments of equal size, the last one maybe
/// shorter, in any order.
// uses-cert: stamp GOLD 9AFA-87E5-4D80-8B85
class MotObject {
public:
    /// The object of this TransportId and header.
    MotObject(TransportId id, const MotHeader& header) noexcept;

    /// Whether the segment is already there.
    [[nodiscard]] bool has(SegmentNumber number) const noexcept;

    /// Takes note of a segment that is not there yet and gives its place
    /// in the body. BadReply when it does not fit the others or the body.
    [[nodiscard]] RadioResult<core::Size<core::bytes>> place(
        const MscGroup& group) noexcept;

    /// Complete when the segments up to the last fill the body.
    [[nodiscard]] ObjectProgress progress() const noexcept;

    /// The TransportId.
    [[nodiscard]] TransportId id() const noexcept;

    /// What the header said.
    [[nodiscard]] const MotHeader& header() const noexcept;

private:
    [[nodiscard]] std::size_t bodyBytes() const noexcept;
    [[nodiscard]] std::optional<std::size_t> lastOffset(
        const MscGroup& group) const noexcept;
    [[nodiscard]] std::optional<std::size_t> plainOffset(
        const MscGroup& group) const noexcept;
    void note(const MscGroup& group) noexcept;

    TransportId id_;
    MotHeader header_;
    SegmentLayout layout_{};
    std::bitset<kMaxSlideSegments> received_{};
    std::size_t filled_{0};
};

}  // namespace radio
