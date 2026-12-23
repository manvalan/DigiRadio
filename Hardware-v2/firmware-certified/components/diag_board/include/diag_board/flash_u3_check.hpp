// uses-cert: stamp-file GOLD 6EE1-5BD5-44E0-D77C
/// @file
/// Check of the flash U3.
#pragma once

#include <cstdint>
#include <optional>

#include "core/monotonic_clock.hpp"
#include "diag/reading_cell.hpp"
#include "platform/platform_error.hpp"
#include "storage/spi_nor_flash.hpp"
#include "storage/u3_bit_bang.hpp"

namespace diag {

/// How the filesystem on U3 failed after the boot.
enum class VolumeFault : std::uint8_t {
    /// The volume did not mount or format.
    Unavailable,
    /// A call on the mounted volume failed.
    Io,
};

/// Why the ID of U3, read again after the boot, is no good.
enum class RereadFault : std::uint8_t {
    /// Another ID answered.
    Changed,
    /// No ID came.
    ReadFailed,
};

/// Reads of the ID after the boot that brought none, since the start.
// uses-cert: stamp GOLD DF97-0128-FF02-62BE
struct ReadErrors {
    /// How many.
    std::uint32_t seen = 0;
};

/// Verdict of U3 from one identification. It passes only when the flash was
/// identified as one of kU3Parts; a part of the board that belongs elsewhere
/// is a wrong part. An error NotPowered means SPI3 was not opened.
/// The detail of an absent flash ends with the three bytes read and, when
/// it was noted, DO with the pull-down and the pull-up: "absent ff ff ff
/// do=0/1".
/// Once a read of the ID after the boot has failed, every detail ends with
/// how many did.
// uses-cert: stamp GOLD 9AA7-20B2-570C-3DD1
class FlashU3Check final : public IDiagCheck {
public:
    /// Records the outcome of one identify() and the identity it left.
    void onIdentify(const platform::PlatformStatus& outcome,
                    const storage::FlashIdentity& identity,
                    core::Instant<core::ms> at);

    /// Keeps the sample of DO of the boot, for the detail of an absent
    /// flash. Call it before onIdentify.
    // uses-cert: stamp GOLD 0566-16FC-DDD4-BE38
    void noteIdleSample(const storage::DoSample& idle) noexcept
    {
        idle_ = idle;
    }

    /// Records that the filesystem on U3 failed.
    void onVolumeFault(VolumeFault fault, core::Instant<core::ms> at);

    /// Records that reading the ID again failed.
    void onRereadFault(RereadFault fault, core::Instant<core::ms> at);

    /// Records that the volume is being formatted: NotRun, so no earlier
    /// pass stands and the image cannot confirm until a new read.
    void onFormatting(core::Instant<core::ms> at);

    /// The cached verdict.
    [[nodiscard]] Reading read() const override;

private:
    /// Publishes the reading with the failed reads, when there were any.
    void publish(const Reading& reading);

    ReadingCell cell_;
    /// Written and read only by the task that publishes.
    ReadErrors errors_;
    std::optional<storage::DoSample> idle_;
};

}  // namespace diag
