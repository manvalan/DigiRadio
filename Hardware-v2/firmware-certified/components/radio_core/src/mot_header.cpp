// uses-cert: stamp-file GOLD EDAF-786E-4EA4-ECE5
/// @file
/// Reading of the MOT header of a picture.

#include "radio/mot_header.hpp"

#include <algorithm>

#include "core/crc32.hpp"

namespace radio {

namespace {

// uses-cert: stamp GOLD 5F47-3F4B-3DEB-7C6A
std::uint32_t byteAt(std::span<const std::byte> bytes,
                     std::size_t at) noexcept
{
    return std::to_integer<std::uint32_t>(bytes[at]);
}

/// The number of up to four bytes, the most significant first.
// uses-cert: stamp GOLD 72E8-8912-80C8-2CE8
std::uint32_t numberOf(std::span<const std::byte> bytes) noexcept
{
    std::uint32_t value = 0;
    for (const std::byte each : bytes) {
        value = (value << kMscByteBits) |
                std::to_integer<std::uint32_t>(each);
    }
    return value;
}

// uses-cert: stamp GOLD 1CAB-7699-E6D3-89D1
std::size_t bodySizeOf(std::span<const std::byte> core) noexcept
{
    return (byteAt(core, kMotBodyAt0) << kMotBodyShift0) |
           (byteAt(core, kMotBodyAt1) << kMotBodyShift1) |
           (byteAt(core, kMotBodyAt2) << kMotBodyShift2) |
           (byteAt(core, kMotBodyAt3) >> kMotBodyLowShift);
}

// uses-cert: stamp GOLD 9215-7966-DEB3-490B
std::size_t headerSizeOf(std::span<const std::byte> core) noexcept
{
    return ((byteAt(core, kMotBodyAt3) & kMotHeaderHighMask)
            << kMotHeaderShift0) |
           (byteAt(core, kMotHeaderAt) << kMotHeaderShift1) |
           (byteAt(core, kMotTypeAt) >> kMotHeaderLowShift);
}

// uses-cert: stamp GOLD BDDD-BD6F-48D8-24BD
std::optional<ImageType> imageOf(std::span<const std::byte> core) noexcept
{
    const std::uint32_t type =
        (byteAt(core, kMotTypeAt) >> kMotTypeShift) & kMotTypeMask;
    const std::uint32_t subtype =
        ((byteAt(core, kMotTypeAt) & 1U) << kMscByteBits) |
        byteAt(core, kMotSubtypeAt);
    if (type != kMotImageType) {
        return std::nullopt;
    }
    if (subtype == kMotJfifSubtype) {
        return ImageType::Jpeg;
    }
    return subtype == kMotPngSubtype ? std::optional(ImageType::Png)
                                     : std::nullopt;
}

/// The header of the core alone, without name or time.
// uses-cert: stamp GOLD CD5E-7A51-E170-2D69
RadioResult<MotHeader> coreOf(std::span<const std::byte> bytes) noexcept
{
    if (bytes.size() < kMotCoreBytes || headerSizeOf(bytes) != bytes.size()) {
        return std::unexpected(RadioError::BadReply);
    }
    const std::size_t body = bodySizeOf(bytes);
    const auto image = imageOf(bytes);
    if (body == 0 || body > kSlideMaxBytes || !image) {
        return std::unexpected(RadioError::BadReply);
    }
    MotHeader header;
    header.body = core::Size<core::bytes>(
        static_cast<std::int64_t>(body));
    header.image = *image;
    return header;
}

/// One parameter of the header extension.
// uses-cert: stamp GOLD F765-75DC-C4D2-54A3
struct Param {
    std::uint8_t id{0};
    std::span<const std::byte> data{};
    /// Bytes of the whole parameter.
    std::size_t bytes{0};
};

/// Where the data of a parameter starts and how long it is.
// uses-cert: stamp GOLD 2A27-F630-E2FB-B778
struct DataPlace {
    std::size_t at{1};
    std::size_t length{0};
};

/// The place of the data behind a DataFieldLength indicator.
// uses-cert: stamp GOLD 25FA-E0EB-DBB2-0F65
std::optional<DataPlace> longPlace(std::span<const std::byte> rest) noexcept
{
    if (rest.size() < kMotShortLengthBytes) {
        return std::nullopt;
    }
    const std::uint32_t first = byteAt(rest, 1);
    if ((first & kMotLongExtension) == 0) {
        return DataPlace{kMotShortLengthBytes, first & kMotLengthMask};
    }
    if (rest.size() < kMotLongLengthBytes) {
        return std::nullopt;
    }
    return DataPlace{kMotLongLengthBytes,
                     ((first & kMotLengthMask) << kMscByteBits) |
                         byteAt(rest, kMotShortLengthBytes)};
}

/// The place of the data that the PLI of the first byte says.
// uses-cert: stamp GOLD 8C93-61E4-00E5-1E1A
std::optional<DataPlace> placeOf(std::span<const std::byte> rest) noexcept
{
    const std::uint32_t pli = byteAt(rest, 0) >> kMotPliShift;
    if (pli == kMotPliLong) {
        return longPlace(rest);
    }
    constexpr std::array<std::size_t, kMotPliLong> kFixed{
        0, kMotPliOneByte, kMotPliFourBytes};
    return DataPlace{1, kFixed[pli]};
}

/// The first parameter of the rest, nothing when it is cut.
// uses-cert: stamp GOLD AF2A-C1AE-A7F9-617E
std::optional<Param> paramAt(std::span<const std::byte> rest) noexcept
{
    const auto place = placeOf(rest);
    if (!place || rest.size() < place->at + place->length) {
        return std::nullopt;
    }
    return Param{
        static_cast<std::uint8_t>(byteAt(rest, 0) & kMotParamIdMask),
        rest.subspan(place->at, place->length), place->at + place->length};
}

/// Seconds from 1970 of the time of day and day of a TriggerTime.
// uses-cert: stamp GOLD 91D1-54BD-B348-7664
std::optional<std::int64_t> secondsOf(
    std::span<const std::byte> data) noexcept
{
    const std::uint32_t word = numberOf(data.first(kMotShortTimeBytes));
    const std::int64_t hour = (word >> kMotHourShift) & kMotHourMask;
    const std::int64_t minute = word & kMotMinuteMask;
    const std::int64_t second =
        data.size() == kMotLongTimeBytes
            ? byteAt(data, kMotShortTimeBytes) >> kMotSecondShift
            : 0;
    if (hour >= kHoursPerDay || minute >= kMinutesPerHour ||
        second >= kSecondsPerMinute) {
        return std::nullopt;
    }
    const std::int64_t day = (word >> kMotDayShift) & kMotDayMask;
    return (day - kUnixEpochMjd) * kSecondsPerDay +
           (hour * kMinutesPerHour + minute) * kSecondsPerMinute + second;
}

/// Whether the parameter is as long as its UTC flag says.
// uses-cert: stamp GOLD B7DA-E229-9764-99AE
bool hasTimeLength(std::span<const std::byte> data) noexcept
{
    if (data.size() < kMotShortTimeBytes) {
        return false;
    }
    const std::uint32_t word = numberOf(data.first(kMotShortTimeBytes));
    return data.size() == ((word & kMotUtcBit) != 0 ? kMotLongTimeBytes
                                                    : kMotShortTimeBytes);
}

/// The time of a TriggerTime parameter; "Now" when it is not valid.
// uses-cert: stamp GOLD 8B46-875D-07DE-D79A
std::optional<TriggerTime> triggerOf(
    std::span<const std::byte> data) noexcept
{
    if (!hasTimeLength(data)) {
        return std::nullopt;
    }
    const std::uint32_t word = numberOf(data.first(kMotShortTimeBytes));
    if ((word & kMotValidityBit) == 0) {
        return TriggerNow{};
    }
    const auto seconds = secondsOf(data);
    if (!seconds) {
        return std::nullopt;
    }
    return core::Delay<core::s>(*seconds);
}

/// Adds what the parameter says to the header; false when it is broken.
// uses-cert: stamp GOLD FAF8-7CBA-3499-0DB5
bool isApplied(MotHeader& header, const Param& param) noexcept
{
    if (param.id == kMotContentNameId) {
        const auto name = param.data.size() > 1
                              ? ContentName::of(param.data)
                              : std::nullopt;
        header.name = name.value_or(ContentName{});
        return name.has_value();
    }
    if (param.id != kMotTriggerTimeId) {
        return true;
    }
    const auto trigger = triggerOf(param.data);
    header.trigger = trigger.value_or(TriggerAbsent{});
    return trigger.has_value();
}

/// The header with its parameters; it must end up with a name.
// uses-cert: stamp GOLD 1689-35AA-FC03-9E64
RadioResult<MotHeader> withParams(
    MotHeader header, std::span<const std::byte> rest) noexcept
{
    while (!rest.empty()) {
        const auto param = paramAt(rest);
        if (!param || !isApplied(header, *param)) {
            return std::unexpected(RadioError::BadReply);
        }
        rest = rest.subspan(param->bytes);
    }
    if (header.name == ContentName{}) {
        return std::unexpected(RadioError::BadReply);
    }
    return header;
}

}  // namespace

// uses-cert: stamp GOLD B1F8-30E7-2A5C-1FE0
std::optional<ContentName> ContentName::of(
    std::span<const std::byte> bytes) noexcept
{
    if (bytes.empty()) {
        return std::nullopt;
    }
    ContentName name;
    std::ranges::copy(bytes.first(std::min(bytes.size(), name.head_.size())),
                      name.head_.begin());
    name.size_ = bytes.size();
    name.print_ = core::Crc32{core::crc32(
        {reinterpret_cast<const std::uint8_t*>(bytes.data()),
         bytes.size()})};
    return name;
}

// uses-cert: stamp GOLD A971-7853-5E34-2E0E
RadioResult<MotHeader> parseMotHeader(
    std::span<const std::byte> bytes) noexcept
{
    const auto header = coreOf(bytes);
    if (!header) {
        return header;
    }
    return withParams(*header, bytes.subspan(kMotCoreBytes));
}

}  // namespace radio
