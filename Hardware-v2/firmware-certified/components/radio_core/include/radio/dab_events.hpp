// uses-cert: stamp-file GOLD 33B8-F133-B86C-CF6A
/// @file
/// The events DAB_GET_EVENT_STATUS tells, all of them.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// The known event bits of one reply, or of several put together.
// uses-cert: stamp GOLD 23D9-C5F0-8168-8A10
class DabEventFlags {
public:
    /// No event.
    DabEventFlags() noexcept = default;

    /// Keeps the known bits of the flag byte.
    explicit DabEventFlags(std::uint8_t byte) noexcept;

    /// The known bits.
    [[nodiscard]] std::uint8_t bits() const noexcept;

    /// Whether a new service list is ready.
    [[nodiscard]] bool hasServiceList() const noexcept;

    /// Whether linking, frequencies or other ensembles changed.
    [[nodiscard]] bool hasLinkingNews() const noexcept;

    /// The events of both.
    [[nodiscard]] DabEventFlags with(DabEventFlags other) const noexcept;

    /// Same events.
    [[nodiscard]] bool operator==(const DabEventFlags&) const noexcept =
        default;

private:
    std::uint8_t bits_ = 0;
};

/// The events read from the chip and not yet taken by their reader: the
/// chip forgets them once acknowledged.
// uses-cert: stamp GOLD 5879-BE60-D6F0-DCBE
class DabEventLog {
public:
    /// Adds what one reply told.
    void add(DabEventFlags news) noexcept;

    /// Everything since the last clear().
    [[nodiscard]] DabEventFlags pending() const noexcept;

    /// Forgets them: the reader has them.
    void clear() noexcept;

private:
    DabEventFlags pending_{};
};

/// Reads a DAB_GET_EVENT_STATUS reply; BadReply when it has no flags. The
/// caller checks reply.accepted() first.
[[nodiscard]] RadioResult<DabEventFlags> parseEventStatus(
    const SiReply& reply) noexcept;

}  // namespace radio
