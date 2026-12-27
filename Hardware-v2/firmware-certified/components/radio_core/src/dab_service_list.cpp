// uses-cert: stamp-file GOLD A9FB-DB1E-FDA8-5956
/// @file
/// Reading of the DAB service list.

#include "radio/dab_service_list.hpp"

#include <algorithm>

#include "reply_bytes.hpp"

namespace radio {

namespace {

using Payload = std::span<const std::uint8_t>;

/// The bytes of the list, SIZE and the bytes it counts, when they hold a
/// header and fit the limits.
// uses-cert: stamp GOLD 93A5-23D2-69FE-6C88
RadioResult<Payload> listBytes(Payload payload) noexcept
{
    if (payload.size() < kListHeaderBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    const std::size_t size =
        readLe16(payload, kListSizeAt) + kListSizeFieldBytes;
    if (size < kListHeaderBytes || size > payload.size() ||
        size > kMaxServiceListBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return payload.first(size);
}

/// Components the record at the start of bytes announces.
// uses-cert: stamp GOLD 7304-0D8A-D3AD-E0FC
std::uint8_t componentCountOf(Payload bytes) noexcept
{
    return bytes[kServiceComponentCountAt] & kComponentCountMask;
}

/// The record at the start of rest, when all of it is there.
// uses-cert: stamp GOLD EF03-7E3F-FD90-AE77
RadioResult<Payload> nextRecord(Payload rest) noexcept
{
    if (rest.size() < kServiceFixedBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    const std::size_t length =
        kServiceFixedBytes + componentCountOf(rest) * kComponentBytes;
    if (rest.size() < length) {
        return std::unexpected(RadioError::BadReply);
    }
    return rest.first(length);
}

/// Fills label with the record's text without its trailing padding.
// uses-cert: stamp GOLD 9641-DE44-F6F1-ADC3
void copyLabel(Payload record,
               std::array<char, kDabLabelBytes + 1>& label) noexcept
{
    const Payload text = record.subspan(kServiceLabelAt, kDabLabelBytes);
    std::size_t length = text.size();
    while (length > 0 &&
           (text[length - 1] == ' ' || text[length - 1] == '\0')) {
        --length;
    }
    std::ranges::copy(text.first(length), label.begin());
}

// uses-cert: stamp GOLD 1090-2B4A-5435-9464
DabService serviceOf(Payload record) noexcept
{
    DabService service{.serviceId = DabServiceId{readLe32(record, 0)},
                       .type = DabServiceType{record[kServiceTypeAt]},
                       .componentCount = componentCountOf(record)};
    for (std::size_t index = 0; index < service.componentCount; ++index) {
        service.componentIds[index] = DabComponentId{
            readLe16(record, kServiceFixedBytes + index * kComponentBytes)};
    }
    copyLabel(record, service.label);
    return service;
}

/// Appends count records of rest to list.
// uses-cert: stamp GOLD F6E5-2C7D-9A0A-A4DE
RadioStatus readServices(Payload rest, std::size_t count,
                         ServiceList& list) noexcept
{
    if (count > kMaxDabServices) {
        return std::unexpected(RadioError::BadReply);
    }
    for (std::size_t index = 0; index < count; ++index) {
        const auto record = nextRecord(rest);
        if (!record) {
            return std::unexpected(record.error());
        }
        list.append(serviceOf(*record));
        rest = rest.subspan(record->size());
    }
    return {};
}

}  // namespace

// uses-cert: stamp GOLD 577B-FABE-CE02-DDBA
std::string_view DabService::name() const noexcept
{
    return label.data();
}

// uses-cert: stamp GOLD A182-7ABB-74CF-24E0
DabServiceKind DabService::kind() const noexcept
{
    const auto info = static_cast<std::uint8_t>(type);
    return (info & kServiceDataFlag) == 0 ? DabServiceKind::Audio
                                          : DabServiceKind::Data;
}

// uses-cert: stamp GOLD 624B-CF2D-B6EF-274A
std::span<const DabService> ServiceList::services() const noexcept
{
    return std::span<const DabService>(items_).first(size_);
}

// uses-cert: stamp GOLD C380-0EAE-C41B-B723
void ServiceList::append(const DabService& service) noexcept
{
    if (size_ < items_.size()) {
        items_[size_] = service;
        ++size_;
    }
}

// uses-cert: stamp GOLD 07CE-8CC9-D7A1-029A
RadioStatus parseServiceList(std::span<const std::uint8_t> payload,
                             ServiceList& list) noexcept
{
    const auto bytes = listBytes(payload);
    if (!bytes) {
        return std::unexpected(bytes.error());
    }
    return readServices(bytes->subspan(kListHeaderBytes),
                        (*bytes)[kListCountAt], list);
}

}  // namespace radio
