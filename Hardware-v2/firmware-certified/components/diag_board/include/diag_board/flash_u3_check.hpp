// uses-cert: stamp-file GOLD 12AE-18DC-8E1E-92BB
/// @file
/// Check of the flash U3.
#pragma once

#include <cstdint>

#include "core/monotonic_clock.hpp"
#include "diag/reading_cell.hpp"
#include "platform/platform_error.hpp"
#include "storage/spi_nor_flash.hpp"

namespace diag {

/// How the filesystem on U3 failed after the boot.
enum class VolumeFault : std::uint8_t {
    /// The volume did not mount or format.
    Unavailable,
    /// A call on the mounted volume failed.
    Io,
};

/// Verdict of U3 from one identification. It passes only when the flash was
/// identified as one of kU3Parts; a part of the board that belongs elsewhere
/// is a wrong part. An error NotPowered means SPI3 was not opened.
// uses-cert: stamp GOLD 0B83-4774-8D4A-56D2
class FlashU3Check final : public IDiagCheck {
public:
    /// Records the outcome of one identify() and the identity it left.
    void onIdentify(const platform::PlatformStatus& outcome,
                    const storage::FlashIdentity& identity,
                    core::Instant<core::ms> at);

    /// Records that the filesystem on U3 failed.
    void onVolumeFault(VolumeFault fault, core::Instant<core::ms> at);

    /// The cached verdict.
    [[nodiscard]] Reading read() const override;

private:
    ReadingCell cell_;
};

}  // namespace diag
