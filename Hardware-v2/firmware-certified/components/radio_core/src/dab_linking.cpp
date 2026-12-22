// uses-cert: stamp-file GOLD FBF4-C04E-9C3A-4CF0
/// @file
/// The linking commands and their replies.

#include "radio/dab_linking.hpp"

#include <optional>
#include <span>

#include "command_bytes.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

using Payload = std::span<const std::uint8_t>;

/// 0xB7 and 0xC1 share the argument layout.
// uses-cert: stamp GOLD 06AC-2959-A6C6-0E1B
SiCommand serviceQuery(std::uint8_t opcode, DabServiceId service) noexcept
{
    SiCommand command = withArg1(opcode, kNoArgument);
    appendZeros(command, kLinkQueryPadBytes);
    appendLe32(command, service.value());
    return command;
}

/// The bytes of the segment at the start of rest, when all are there.
// uses-cert: stamp GOLD C5DE-2571-1D00-9E66
RadioResult<Payload> segmentOf(Payload rest) noexcept
{
    if (rest.size() < kSegmentHeaderBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    const std::size_t length =
        kSegmentHeaderBytes + rest[kSegmentCountAt] * kLinkIdBytes;
    if (rest.size() < length) {
        return std::unexpected(RadioError::BadReply);
    }
    return rest.first(length);
}

/// The header of a segment.
// uses-cert: stamp GOLD 2FA9-49D5-2689-43BE
LinkageSet headerOf(Payload segment) noexcept
{
    const std::uint8_t flags = segment[kSegmentFlagsAt];
    return LinkageSet{
        LinkageSetNumber{readLe16(segment, 0)},
        (flags & kLinkActiveBit) != 0 ? LinkActivation::Active
                                      : LinkActivation::Inactive,
        (flags & kLinkHardBit) != 0 ? LinkHardness::Hard
                                    : LinkHardness::Soft,
        static_cast<LinkKind>((flags >> kLinkKindShift) & kLinkKindMask)};
}

/// A segment with its identifiers; those past the room are dropped.
// uses-cert: stamp GOLD 8CBE-C843-615E-C2D2
LinkageSet setOf(Payload segment) noexcept
{
    LinkageSet set = headerOf(segment);
    for (std::size_t at = kSegmentHeaderBytes; at < segment.size();
         at += kLinkIdBytes) {
        static_cast<void>(set.ids.append(LinkId{readLe32(segment, at)}));
    }
    return set;
}

/// Where an entry leads, when this radio can go there.
// uses-cert: stamp GOLD 8794-F87D-CCD5-0CF9
std::optional<FiTarget> targetOf(Payload entry) noexcept
{
    if (entry[kFiRnmAt] == kRnmDabEnsemble) {
        const auto channel = DabChannel::fromIndex(entry[kFiIndexAt]);
        return channel ? std::optional<FiTarget>(*channel) : std::nullopt;
    }
    if (entry[kFiRnmAt] != kRnmFmRds) {
        return std::nullopt;
    }
    const auto khz = static_cast<std::int32_t>(
        readLe32(entry, kFiFrequencyAt) / kHzPerKhz);
    const auto fm = FmFrequency::make(core::Frequency<core::kHz>{khz});
    return fm ? std::optional<FiTarget>(*fm) : std::nullopt;
}

/// The bytes of the entries. AN649 does not say whether LENGTH_FI_LIST
/// counts entries or bytes: entries when they all fit, else bytes.
// uses-cert: stamp GOLD 7F64-420B-1681-1645
RadioResult<Payload> entryBytes(Payload payload) noexcept
{
    if (payload.size() < kFiListAt) {
        return std::unexpected(RadioError::BadReply);
    }
    const std::size_t length = readLe32(payload, 0);
    const Payload rest = payload.subspan(kFiListAt);
    if (length <= rest.size() / kFiEntryBytes) {
        return rest.first(length * kFiEntryBytes);
    }
    if (length % kFiEntryBytes != 0 || length > rest.size()) {
        return std::unexpected(RadioError::BadReply);
    }
    return rest.first(length);
}

}  // namespace

// uses-cert: stamp GOLD 62CA-13B5-3F01-0467
SiCommand dabGetServiceLinking(DabServiceId service) noexcept
{
    return serviceQuery(kOpDabGetServiceLinking, service);
}

// uses-cert: stamp GOLD 6706-57B1-FE80-8DD1
SiCommand dabGetOeServices(DabServiceId service) noexcept
{
    return serviceQuery(kOpDabGetOeServices, service);
}

// uses-cert: stamp GOLD D198-C75F-20F5-6D0C
SiCommand dabGetFreqInfo() noexcept
{
    return withArg1(kOpDabGetFreqInfo, kNoArgument);
}

// uses-cert: stamp GOLD 5732-5E5A-0157-E6D0
RadioResult<LinkageSets> parseServiceLinking(const SiReply& reply) noexcept
{
    const Payload payload = reply.payload();
    if (payload.size() < kLinkItemsAt) {
        return std::unexpected(RadioError::BadReply);
    }
    LinkageSets sets;
    Payload rest = payload.subspan(kLinkItemsAt);
    for (std::size_t left = payload[kLinkCountAt]; left > 0; --left) {
        const auto segment = segmentOf(rest);
        if (!segment) {
            return std::unexpected(segment.error());
        }
        static_cast<void>(sets.append(setOf(*segment)));
        rest = rest.subspan(segment->size());
    }
    return sets;
}

// uses-cert: stamp GOLD 10EF-6478-FA5F-D561
RadioResult<OtherEnsembles> parseOeServices(const SiReply& reply) noexcept
{
    const Payload payload = reply.payload();
    if (payload.size() < kLinkItemsAt ||
        payload.size() <
            kLinkItemsAt + payload[kLinkCountAt] * kEnsembleIdBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    OtherEnsembles ensembles;
    for (std::size_t index = 0; index < payload[kLinkCountAt]; ++index) {
        static_cast<void>(ensembles.append(DabEnsembleId{
            readLe16(payload, kLinkItemsAt + index * kEnsembleIdBytes)}));
    }
    return ensembles;
}

// uses-cert: stamp GOLD DFB3-8452-5E95-044F
RadioResult<FrequencyEntries> parseFreqInfo(const SiReply& reply) noexcept
{
    const auto bytes = entryBytes(reply.payload());
    if (!bytes) {
        return std::unexpected(bytes.error());
    }
    FrequencyEntries entries;
    for (std::size_t at = 0; at < bytes->size(); at += kFiEntryBytes) {
        const Payload entry = bytes->subspan(at, kFiEntryBytes);
        if (const auto target = targetOf(entry)) {
            static_cast<void>(
                entries.append({FiKey{readLe32(entry, 0)}, *target}));
        }
    }
    return entries;
}

}  // namespace radio
