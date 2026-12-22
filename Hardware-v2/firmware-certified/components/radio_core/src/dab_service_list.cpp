// uses-cert: stamp-file GOLD A406-EF7D-DD62-00A3
/// @file
/// Reading of the DAB service list.

#include "radio/dab_service_list.hpp"

#include <algorithm>

#include "reply_bytes.hpp"

namespace radio {

namespace {

using Payload = std::span<const std::uint8_t>;

/// The bytes SIZE counts, when they hold a header and fit the limits.
// uses-cert: stamp GOLD 4965-EA0B-EFA1-C1EB
RadioResult<Payload> listBytes(Payload payload) noexcept
{
    if (payload.size() < kListHeaderBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    const std::size_t size = readLe16(payload, kListSizeAt);
    if (size < kListHeaderBytes || size > payload.size() ||
        size > kMaxServiceListBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return payload.first(size);
}

/// Components the record at the start of bytes announces.
// uses-cert: stamp GOLD 30CB-455A-3DAB-8C27
std::uint8_t componentCountOf(Payload bytes) noexcept
{
    return bytes[kServiceComponentCountAt] & kComponentCountMask;
}

/// The record at the start of rest, when all of it is there.
// uses-cert: stamp GOLD 133E-7069-A2B3-B1D8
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
// uses-cert: stamp GOLD 639B-CC64-F427-1424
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

// uses-cert: stamp GOLD ABAC-08D4-C58F-5A23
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

/// Reads count records from rest.
// uses-cert: stamp GOLD D629-03E7-7E08-1DDA
RadioResult<ServiceList> readServices(Payload rest,
                                      std::size_t count) noexcept
{
    if (count > kMaxDabServices) {
        return std::unexpected(RadioError::BadReply);
    }
    ServiceList list;
    for (std::size_t index = 0; index < count; ++index) {
        const auto record = nextRecord(rest);
        if (!record) {
            return std::unexpected(record.error());
        }
        list.append(serviceOf(*record));
        rest = rest.subspan(record->size());
    }
    return list;
}

}  // namespace

// uses-cert: stamp GOLD AFFE-438D-158B-6DCA
std::string_view DabService::name() const noexcept
{
    return label.data();
}

// uses-cert: stamp GOLD C149-26D0-3D1E-06BD
std::span<const DabService> ServiceList::services() const noexcept
{
    return std::span<const DabService>(items_).first(size_);
}

// uses-cert: stamp GOLD 57A9-1646-8037-C193
void ServiceList::append(const DabService& service) noexcept
{
    if (size_ < items_.size()) {
        items_[size_] = service;
        ++size_;
    }
}

// uses-cert: stamp GOLD FCEE-C0BB-29DA-05DA
RadioResult<ServiceList> parseServiceList(
    std::span<const std::uint8_t> payload) noexcept
{
    const auto bytes = listBytes(payload);
    if (!bytes) {
        return std::unexpected(bytes.error());
    }
    return readServices(bytes->subspan(kListHeaderBytes),
                        (*bytes)[kListCountAt]);
}

// uses-cert: stamp GOLD 438C-EC14-082D-5076
RadioResult<ListNews> parseEventStatus(const SiReply& reply) noexcept
{
    const auto payload = reply.payload();
    if (payload.size() < kEventPayloadBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    const bool ready = (payload[kEventFlagsAt] & kEventServiceListBit) != 0;
    return ready ? ListNews::Ready : ListNews::Unchanged;
}

}  // namespace radio
