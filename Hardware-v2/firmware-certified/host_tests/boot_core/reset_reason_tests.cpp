// uses-cert: stamp-file GOLD 6B9A-04AE-E4D1-EDF2
/// @file
/// Host tests of the mapping from the raw reset cause to the reset kind.

#include <array>
#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "boot/reset_history.hpp"
#include "boot/reset_reason.hpp"

namespace {

/// One raw reset cause with the reset kind it must map to.
// uses-cert: stamp GOLD D94D-0DAF-7204-05ED
struct MappingCase {
    boot::RawResetReason raw;
    boot::ResetKind kind;
};

/// Every raw reset cause with the kind the boot path must see for it.
constexpr std::array kMappingCases = {
    MappingCase{boot::RawResetReason::PowerOn, boot::ResetKind::PowerOn},
    MappingCase{boot::RawResetReason::External, boot::ResetKind::External},
    MappingCase{boot::RawResetReason::Software, boot::ResetKind::Software},
    MappingCase{boot::RawResetReason::Panic, boot::ResetKind::Panic},
    MappingCase{boot::RawResetReason::InterruptWdt,
                boot::ResetKind::Watchdog},
    MappingCase{boot::RawResetReason::TaskWdt, boot::ResetKind::Watchdog},
    MappingCase{boot::RawResetReason::OtherWdt, boot::ResetKind::Watchdog},
    MappingCase{boot::RawResetReason::Brownout, boot::ResetKind::Brownout},
    MappingCase{boot::RawResetReason::DeepSleep,
                boot::ResetKind::DeepSleep},
    MappingCase{boot::RawResetReason::Unknown, boot::ResetKind::Other},
};

}  // namespace

/// Each raw cause is mapped to exactly the kind listed for it.
// uses-cert: stamp GOLD 5B6F-7EB7-599B-275B
TEST(ResetReasonMapping, EveryRawReasonMapsToItsKind)
{
    for (const MappingCase& mapping : kMappingCases) {
        EXPECT_EQ(boot::mapResetReason(mapping.raw), mapping.kind);
    }
}

/// All three watchdog causes count as the one watchdog kind.
// uses-cert: stamp GOLD CF72-BF77-05EE-9C70
TEST(ResetReasonMapping, EveryWatchdogCauseIsTheWatchdogKind)
{
    EXPECT_EQ(boot::mapResetReason(boot::RawResetReason::InterruptWdt),
              boot::ResetKind::Watchdog);
    EXPECT_EQ(boot::mapResetReason(boot::RawResetReason::TaskWdt),
              boot::ResetKind::Watchdog);
    EXPECT_EQ(boot::mapResetReason(boot::RawResetReason::OtherWdt),
              boot::ResetKind::Watchdog);
}

/// A cause outside the known values is treated as a fault, never as normal.
// uses-cert: stamp GOLD F4B0-3652-6954-525E
TEST(ResetReasonMapping, AnUnknownValueIsTreatedAsOther)
{
    const auto unknown = static_cast<boot::RawResetReason>(
        std::numeric_limits<std::uint8_t>::max());
    EXPECT_EQ(boot::mapResetReason(unknown), boot::ResetKind::Other);
}
