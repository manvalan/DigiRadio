// uses-cert: stamp-file GOLD 06EC-8ECF-EA27-2A83
/// @file
/// Verdict of the flash U3.

#include "diag_board/flash_u3_check.hpp"

#include <algorithm>
#include <array>
#include <string>

#include "diag_board/diag_board_constants.hpp"
#include "diag_board/hex_reading.hpp"
#include "diag/reading_stamp.hpp"

namespace diag {

namespace {

/// One identification and when it was made.
// uses-cert: stamp GOLD 4C1E-A40D-EFC6-C766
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
// uses-cert: stamp GOLD 42FE-421C-43B7-C701
Reading withId(Outcome outcome, std::string_view words,
               const Identification& seen) noexcept
{
    const std::array bytes{seen.id.manufacturer, seen.id.type,
                           seen.id.capacity};
    return makeHexReading(outcome, {words, bytes}, seen.atMs);
}

/// Adds a space and the two lower case digits of a byte.
// uses-cert: stamp GOLD 7B0E-C542-A408-88BF
void appendByte(std::string& text, std::uint8_t byte)
{
    text += ' ';
    text += kLowerHexDigits[byte >> kBitsPerHexDigit];
    text += kLowerHexDigits[byte & kLowHexDigitMask];
}

/// The digit of a level.
// uses-cert: stamp GOLD A82E-94F4-EFC6-CC2B
char digitOf(core::PinLevel level) noexcept
{
    return level == core::PinLevel::High ? '1' : '0';
}

/// An absent flash: the bytes read and what DO did.
// uses-cert: stamp GOLD EF64-400A-931D-4B76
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
// uses-cert: stamp GOLD 80AE-478C-7FB1-B6B3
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
// uses-cert: stamp GOLD 6333-9F43-AA6F-4117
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
// uses-cert: stamp GOLD D1AB-D5DF-CC11-C0DA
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
// uses-cert: stamp GOLD E804-DD14-7423-60B7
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

// uses-cert: stamp GOLD 2DCE-D331-D00D-890F
void FlashU3Check::onIdentify(const platform::PlatformStatus& outcome,
                              const storage::FlashIdentity& identity,
                              core::Instant<core::ms> at)
{
    publish(identity.readId
                ? judgeId({outcome, *identity.readId, identity.part,
                           stampOf(at), idle_})
                : withoutId(outcome, stampOf(at)));
}

// uses-cert: stamp GOLD CF6A-4FAF-CC7E-AE56
void FlashU3Check::onVolumeFault(VolumeFault fault,
                                 core::Instant<core::ms> at)
{
    publish(makeReading(Outcome::Failed,
                        fault == VolumeFault::Io ? kVolumeIoDetail
                                                 : kVolumeUnavailableDetail,
                        stampOf(at)));
}

// uses-cert: stamp GOLD BFEC-432B-7D59-4A02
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

// uses-cert: stamp GOLD 01FE-12C8-E915-23EF
void FlashU3Check::onFormatting(core::Instant<core::ms> at)
{
    publish(makeReading(Outcome::NotRun, kFormattingDetail, stampOf(at)));
}

// uses-cert: stamp GOLD D227-C657-4B6F-FD06
Reading FlashU3Check::read() const
{
    return cell_.read();
}

// uses-cert: stamp GOLD 257C-AB2A-3C2A-2F0E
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
