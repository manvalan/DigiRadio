// uses-cert: stamp-file GOLD C805-6814-FBA7-D5A5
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
#include "radio/dab_ids.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// The byte that says what a service carries. Opaque until its values are
/// read from the programming guide.
enum class DabServiceType : std::uint8_t {};

/// One service of the ensemble.
// uses-cert: stamp GOLD 231B-0E34-C6F2-A949
struct DabService {
    /// DAB service identifier.
    DabServiceId serviceId{0};
    /// Service type byte of the list.
    DabServiceType type{};
    /// How many entries of componentIds count.
    std::uint8_t componentCount{0};
    /// Component identifiers.
    DabComponentIds componentIds = blankComponents(
        std::make_index_sequence<kMaxDabComponents>{});
    /// Label without trailing padding, ended by a zero.
    std::array<char, kDabLabelBytes + 1> label{};

    /// Label as text, in the character set the ensemble uses.
    [[nodiscard]] std::string_view name() const noexcept;
};

/// The services of one ensemble, at most kMaxDabServices.
// uses-cert: stamp GOLD 4373-EC88-B494-9BBC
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
