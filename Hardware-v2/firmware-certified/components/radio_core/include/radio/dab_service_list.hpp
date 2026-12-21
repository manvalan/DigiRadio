// uses-cert: stamp-file GOLD 3CD5-3F9B-764E-6C19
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

namespace radio {

/// One service of the ensemble.
// uses-cert: stamp GOLD EC65-2F36-0562-F22E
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

/// Reads a GET_DIGITAL_SERVICE_LIST payload (SiReply::payload()). BadReply
/// when SIZE does not fit the bytes, a service is cut, or the list is
/// beyond the limits.
[[nodiscard]] RadioResult<ServiceList> parseServiceList(
    std::span<const std::uint8_t> payload) noexcept;

}  // namespace radio
