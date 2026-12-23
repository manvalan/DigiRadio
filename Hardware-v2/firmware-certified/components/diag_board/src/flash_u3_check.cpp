// uses-cert: stamp-file GOLD AB3D-2CAC-FAD4-844C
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
// uses-cert: stamp GOLD 2D90-2689-0EE7-FB80
struct Identification {
    /// What identify() returned.
    const platform::PlatformStatus& outcome;
    /// The ID bytes it read; there are some.
    storage::JedecId id;
    /// The part the driver holds, if any.
    std::optional<storage::FlashPart> part;
    /// Its instant.
    std::uint32_t atMs;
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
// uses-cert: stamp GOLD 7DDA-4A24-4ABB-C44D
Reading judgeId(const Identification& seen) noexcept
{
    switch (storage::diagVerdict(seen.id, kU3Parts).reason) {
    case storage::FlashReason::Absent:
        return makeReading(Outcome::Failed, kFlashAbsentDetail, seen.atMs);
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

// uses-cert: stamp GOLD 5618-D618-2030-0359
void FlashU3Check::onIdentify(const platform::PlatformStatus& outcome,
                              const storage::FlashIdentity& identity,
                              core::Instant<core::ms> at)
{
    publish(identity.readId
                ? judgeId({outcome, *identity.readId, identity.part,
                           stampOf(at)})
                : withoutId(outcome, stampOf(at)));
}

// uses-cert: stamp GOLD 3339-8F33-4E82-26FA
void FlashU3Check::onVolumeFault(VolumeFault fault,
                                 core::Instant<core::ms> at)
{
    publish(makeReading(Outcome::Failed,
                        fault == VolumeFault::Io ? kVolumeIoDetail
                                                 : kVolumeUnavailableDetail,
                        stampOf(at)));
}

// uses-cert: stamp GOLD 5998-7B0F-7BDF-FB38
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

// uses-cert: stamp GOLD 5FDC-5927-16EC-52D8
void FlashU3Check::onFormatting(core::Instant<core::ms> at)
{
    publish(makeReading(Outcome::NotRun, kFormattingDetail, stampOf(at)));
}

// uses-cert: stamp GOLD 0A10-637B-25FE-513C
Reading FlashU3Check::read() const
{
    return cell_.read();
}

// uses-cert: stamp GOLD AF62-CE93-FACD-F7B8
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
