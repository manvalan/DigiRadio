// uses-cert: stamp-file GOLD CC15-893B-6D08-E8CE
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

}  // namespace

// uses-cert: stamp GOLD C149-26D0-3D1E-06BD
std::span<const DabService> ServiceList::services() const noexcept
{
    return std::span<const DabService>(items_).first(size_);
}

// uses-cert: stamp GOLD B540-005E-CC47-A672
RadioResult<ServiceList> parseServiceList(
    std::span<const std::uint8_t> payload) noexcept
{
    const auto bytes = listBytes(payload);
    if (!bytes) {
        return std::unexpected(bytes.error());
    }
    return ServiceList{};
}

}  // namespace radio
