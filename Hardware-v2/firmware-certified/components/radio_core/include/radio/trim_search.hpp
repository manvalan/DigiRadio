// uses-cert: stamp-file GOLD 40FA-31A1-C39F-5D6A
/// @file
/// The search of CTUN: which one to try, and the winner.
#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <span>

#include "core/quantity.hpp"
#include "radio/crystal_constants.hpp"
#include "radio/crystal_job_types.hpp"
#include "radio/crystal_types.hpp"
#include "radio/xtal_error.hpp"

namespace radio {

/// Tries CTUN from 0 up every kCtunStep until trimSearchEnds or past
/// kCrystalTrimMax; the winner is bestTrim of the points. A search kept off
/// tries nothing and wins with the CTUN in use. Pure: no chip.
// uses-cert: stamp GOLD 56BC-7245-2CC0-54CB
class TrimSearch {
public:
    /// Searches, or keeps the CTUN in use.
    TrimSearch(TrimChoice choice, CrystalTrim inUse) noexcept;

    /// The CTUN to try now; none once the search is over.
    [[nodiscard]] std::optional<CrystalTrim> trial() const noexcept;

    /// The error of the trial: the next CTUN, or the end.
    void note(core::Deviation<core::ppm> offset) noexcept;

    /// The points so far, in the order tried.
    [[nodiscard]] std::span<const TrimPoint> points() const noexcept;

    /// The CTUN of the XTAL_FREQ phase: the one in use when nothing was
    /// tried, else bestTrim of the points.
    [[nodiscard]] std::expected<CrystalTrim, XtalError> winner()
        const noexcept;

private:
    std::array<TrimPoint, kTrimCandidates> points_{};
    std::size_t count_ = 0;
    std::optional<CrystalTrim> trial_;
    CrystalTrim inUse_;
};

}  // namespace radio
