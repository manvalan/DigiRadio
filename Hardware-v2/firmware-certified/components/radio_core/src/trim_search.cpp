// uses-cert: stamp-file GOLD D55A-B32D-084B-FEEA
/// @file
/// The search of CTUN.

#include "radio/trim_search.hpp"

#include "radio/crystal_math.hpp"

namespace radio {

// uses-cert: stamp GOLD BEA0-A2D3-7370-DA39
TrimSearch::TrimSearch(TrimChoice choice, CrystalTrim inUse) noexcept
    : inUse_(inUse)
{
    if (choice == TrimChoice::Search) {
        trial_ = CrystalTrim::fixed(0);
    }
}

// uses-cert: stamp GOLD 2DF9-2A64-2C00-520A
std::optional<CrystalTrim> TrimSearch::trial() const noexcept
{
    return trial_;
}

// uses-cert: stamp GOLD F526-A869-4544-71F0
void TrimSearch::note(core::Deviation<core::ppm> offset) noexcept
{
    if (!trial_ || count_ == points_.size()) {
        return;
    }
    points_[count_++] = {*trial_, offset};
    trial_ = trimSearchEnds(points()) ? std::nullopt : nextTrim(*trial_);
}

// uses-cert: stamp GOLD 669B-801A-8FB1-FCFF
std::span<const TrimPoint> TrimSearch::points() const noexcept
{
    return std::span(points_).first(count_);
}

// uses-cert: stamp GOLD 132A-7F89-ABE3-2922
std::expected<CrystalTrim, XtalError> TrimSearch::winner() const noexcept
{
    if (count_ == 0) {
        return inUse_;
    }
    return bestTrim(points());
}

}  // namespace radio
