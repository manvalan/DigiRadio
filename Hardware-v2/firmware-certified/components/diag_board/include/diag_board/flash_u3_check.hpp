// uses-cert: stamp-file GOLD F350-F9AF-D76A-1099
/// @file
/// Check of the flash U3.
#pragma once

#include "core/monotonic_clock.hpp"
#include "diag/reading_cell.hpp"
#include "platform/platform_error.hpp"
#include "storage/spi_nor_flash.hpp"

namespace diag {

/// Verdict of U3 from one identification. It passes only when the flash was
/// identified as one of kU3Parts; a part of the board that belongs elsewhere
/// is a wrong part. An error NotPowered means SPI3 was not opened.
// uses-cert: stamp GOLD 5C7F-DBBB-CE27-A54D
class FlashU3Check final : public IDiagCheck {
public:
    /// Records the outcome of one identify() and the identity it left.
    void onIdentify(const platform::PlatformStatus& outcome,
                    const storage::FlashIdentity& identity,
                    core::Instant<core::ms> at);

    /// The cached verdict.
    [[nodiscard]] Reading read() const override;

private:
    ReadingCell cell_;
};

}  // namespace diag
