// uses-cert: stamp-file GOLD 1E8B-4DE7-BADC-4577
/// @file
/// Services of a DAB ensemble, read from GET_DIGITAL_SERVICE_LIST. The
/// storage is fixed: a longer list is refused, never grown into.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "radio/dab_constants.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// One service of the ensemble.
// uses-cert: stamp GOLD 7F3B-8310-5614-BE99
struct DabService {
    /// DAB service identifier.
    std::uint32_t serviceId;
    /// Service type byte of the list.
    std::uint8_t type;
    /// How many entries of componentIds count.
    std::uint8_t componentCount;
    /// Component identifiers.
    std::array<std::uint16_t, kMaxDabComponents> componentIds;
    /// Label without trailing padding, ended by a zero.
    std::array<char, kDabLabelBytes + 1> label;

    /// Label as text, in the character set the ensemble uses.
    [[nodiscard]] std::string_view name() const noexcept;
};

/// The services of one ensemble, at most kMaxDabServices.
// uses-cert: stamp GOLD 6C09-1C33-B7C9-88CD
class ServiceList {
public:
    /// Services in the order of the chip.
    [[nodiscard]] std::span<const DabService> services() const noexcept;

    /// Adds a service; ignored when the list is full.
    void append(const DabService& service) noexcept;

private:
    std::array<DabService, kMaxDabServices> items_{};
    std::size_t size_ = 0;
};

/// What the chip says about the service list since it was last asked.
enum class ListNews : std::uint8_t {
    /// Nothing new.
    Unchanged,
    /// A new list is ready to be read.
    Ready,
};

/// Reads a DAB_GET_EVENT_STATUS reply; BadReply when it has no flags. The
/// caller checks reply.accepted() first.
[[nodiscard]] RadioResult<ListNews> parseEventStatus(
    const SiReply& reply) noexcept;

/// Reads a GET_DIGITAL_SERVICE_LIST payload (SiReply::payload()). BadReply
/// when SIZE does not fit the bytes, a service is cut, or the list is
/// beyond the limits.
[[nodiscard]] RadioResult<ServiceList> parseServiceList(
    std::span<const std::uint8_t> payload) noexcept;

}  // namespace radio
