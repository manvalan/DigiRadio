// uses-cert: stamp-file GOLD 4725-BDBC-127A-0233
/// @file
/// Verdict of the flash U3.

#include "diag_board/flash_u3_check.hpp"

#include <algorithm>
#include <array>
#include <string>

#include "diag_board/diag_board_constants.hpp"
#include "diag_board/hex_reading.hpp"
#include "diag_board/reading_stamp.hpp"

namespace diag {

namespace {

/// One identification and when it was made.
// uses-cert: stamp GOLD 863C-2974-1F39-63EA
struct Identification {
    /// What identify() returned.
    const platform::PlatformStatus& outcome;
    /// The ID bytes it read; there are some.
    storage::JedecId id;
    /// The part the driver holds, if any.
    std::optional<storage::FlashPart> part;
    /// Its instant.
    std::uint32_t atMs;
    /// DO of the boot, if noted.
    std::optional<storage::DoSample> idle;
};

/// A detail that ends with the three ID bytes.
// uses-cert: stamp GOLD DDDC-E1B5-01B5-5265
Reading withId(Outcome outcome, std::string_view words,
               const Identification& seen) noexcept
{
    const std::array bytes{seen.id.manufacturer, seen.id.type,
                           seen.id.capacity};
    return makeHexReading(outcome, {words, bytes}, seen.atMs);
}

/// Adds a space and the two lower case digits of a byte.
// uses-cert: stamp GOLD A31D-7838-D199-5CDC
void appendByte(std::string& text, std::uint8_t byte)
{
    text += ' ';
    text += kLowerHexDigits[byte >> kBitsPerHexDigit];
    text += kLowerHexDigits[byte & kLowHexDigitMask];
}

/// The digit of a level.
// uses-cert: stamp GOLD 9758-3EB8-EE66-4EF4
char digitOf(core::PinLevel level) noexcept
{
    return level == core::PinLevel::High ? '1' : '0';
}

/// An absent flash: the bytes read and what DO did.
// uses-cert: stamp GOLD 582F-35CC-0F86-2CBF
Reading absent(const Identification& seen)
{
    std::string detail{kFlashAbsentDetail};
    for (const std::uint8_t byte :
         {seen.id.manufacturer, seen.id.type, seen.id.capacity}) {
        appendByte(detail, byte);
    }
    if (seen.idle) {
        detail.append(kDoSampleWords);
        detail += digitOf(seen.idle->pulledDown);
        detail += '/';
        detail += digitOf(seen.idle->pulledUp);
    }
    return makeReading(Outcome::Failed, detail, seen.atMs);
}

/// Why a part of U3 that answered is not one the driver holds; empty when
/// it holds it.
// uses-cert: stamp GOLD FD68-A36F-357C-52AE
std::string_view heldFailure(const Identification& seen) noexcept
{
    const auto& outcome = seen.outcome;
    if (!outcome &&
        outcome.error() == platform::PlatformError::WriteProtected) {
        return kWriteProtectedDetail;
    }
    return outcome && seen.part ? std::string_view{} : kUnidentifiedDetail;
}

/// The verdict on an ID that is one of kU3Parts.
// uses-cert: stamp GOLD 3BA5-E6FC-3EED-C041
Reading judgeHeld(const Identification& seen) noexcept
{
    const std::string_view failure = heldFailure(seen);
    if (!failure.empty()) {
        return makeReading(Outcome::Failed, failure, seen.atMs);
    }
    if (!std::ranges::contains(kU3Parts, *seen.part)) {
        return withId(Outcome::Failed, kWrongPartWords, seen);
    }
    return withId(Outcome::Passed, kPassedPartWords, seen);
}

/// The verdict on the ID that was read.
// uses-cert: stamp GOLD C734-F18A-A365-72C8
Reading judgeId(const Identification& seen)
{
    switch (storage::diagVerdict(seen.id, kU3Parts).reason) {
    case storage::FlashReason::Absent:
        return absent(seen);
    case storage::FlashReason::UnknownPart:
        return withId(Outcome::Failed, kUnknownPartWords, seen);
    case storage::FlashReason::WrongPart:
        return withId(Outcome::Failed, kWrongPartWords, seen);
    case storage::FlashReason::None:
        break;
    }
    return judgeHeld(seen);
}

/// The verdict of an identification that read no ID.
// uses-cert: stamp GOLD 1929-471C-ACB2-D90A
Reading withoutId(const platform::PlatformStatus& outcome,
                  std::uint32_t atMs) noexcept
{
    const bool closed =
        !outcome && outcome.error() == platform::PlatformError::NotPowered;
    return makeReading(Outcome::Failed,
                       closed ? kBusUnavailableDetail : kSpiErrorDetail,
                       atMs);
}

}  // namespace

// uses-cert: stamp GOLD 34E4-66A7-A37F-B0F1
void FlashU3Check::onIdentify(const platform::PlatformStatus& outcome,
                              const storage::FlashIdentity& identity,
                              core::Instant<core::ms> at)
{
    publish(identity.readId
                ? judgeId({outcome, *identity.readId, identity.part,
                           stampOf(at), idle_})
                : withoutId(outcome, stampOf(at)));
}

// uses-cert: stamp GOLD 6BF0-CA15-D2ED-A2A7
void FlashU3Check::onVolumeFault(VolumeFault fault,
                                 core::Instant<core::ms> at)
{
    publish(makeReading(Outcome::Failed,
                        fault == VolumeFault::Io ? kVolumeIoDetail
                                                 : kVolumeUnavailableDetail,
                        stampOf(at)));
}

// uses-cert: stamp GOLD 3404-3ED4-3614-BA89
void FlashU3Check::onRereadFault(RereadFault fault,
                                 core::Instant<core::ms> at)
{
    if (fault == RereadFault::ReadFailed) {
        ++errors_.seen;
    }
    publish(makeReading(Outcome::Failed,
                        fault == RereadFault::Changed ? kIdentityChangedDetail
                                                      : kReadFailedDetail,
                        stampOf(at)));
}

// uses-cert: stamp GOLD 54D7-3666-1081-CB4E
void FlashU3Check::onFormatting(core::Instant<core::ms> at)
{
    publish(makeReading(Outcome::NotRun, kFormattingDetail, stampOf(at)));
}

// uses-cert: stamp GOLD 88FB-483A-1B4C-5BEF
Reading FlashU3Check::read() const
{
    return cell_.read();
}

// uses-cert: stamp GOLD 6591-95E8-5C0F-716E
void FlashU3Check::publish(const Reading& reading)
{
    if (errors_.seen == 0) {
        cell_.publish(reading);
        return;
    }
    std::string detail{reading.detail.data()};
    detail.append(kReadErrorsWords).append(std::to_string(errors_.seen));
    cell_.publish(makeReading(reading.outcome, detail, reading.takenAtMs));
}

}  // namespace diag
