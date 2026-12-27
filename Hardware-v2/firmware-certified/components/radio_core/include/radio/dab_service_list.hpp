// uses-cert: stamp-file GOLD 012A-F26B-0806-9F5B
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

/// Info1 of a service record (AN649 table 14, p. 421): SrvLinking in bit
/// 6, the programme type in bits 5 to 1, the P/D flag in bit 0.
enum class DabServiceType : std::uint8_t {};

/// What a service carries, by its P/D flag.
enum class DabServiceKind : std::uint8_t {
    /// A programme: "P/D Flag ... set to 0 for a program (audio) service".
    Audio,
    /// Data, such as EPG or SPI: the flag set to 1.
    Data,
};

/// One service of the ensemble.
// uses-cert: stamp GOLD 5FCE-724E-B4DC-F07F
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

    /// Programme or data, by the P/D flag of the type byte.
    [[nodiscard]] DabServiceKind kind() const noexcept;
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

/// Reads a GET_DIGITAL_SERVICE_LIST payload (SiReply::payload()) into
/// list, which the caller owns and gives empty: the list is filled where
/// it is, never copied over the stack. BadReply when SIZE does not fit the
/// bytes, a service is cut, or the list is beyond the limits; the list then
/// holds what was read before the error, and the caller drops it.
[[nodiscard]] RadioStatus parseServiceList(
    std::span<const std::uint8_t> payload, ServiceList& list) noexcept;

}  // namespace radio
