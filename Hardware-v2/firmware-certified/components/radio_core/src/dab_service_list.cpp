// uses-cert: stamp-file GOLD 3BC7-B7FF-8897-EDF4
/// @file
/// Reading of the DAB service list.

#include "radio/dab_service_list.hpp"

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

// uses-cert: stamp GOLD 44E0-0921-586E-841E
DabService serviceOf(Payload record) noexcept
{
    DabService service{readLe32(record, 0), record[kServiceTypeAt],
                       componentCountOf(record), {}, {}};
    for (std::size_t index = 0; index < service.componentCount; ++index) {
        service.componentIds[index] =
            readLe16(record, kServiceFixedBytes + index * kComponentBytes);
    }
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

}  // namespace radio
