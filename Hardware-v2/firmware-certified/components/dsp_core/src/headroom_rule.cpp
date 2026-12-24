// uses-cert: stamp-file GOLD 66BC-5ED2-0695-0922
/// @file
/// The headroom rule of the v6 mixer.

#include "dsp/headroom_rule.hpp"

#include <algorithm>

namespace dsp::mixer {

namespace {

/// The headroom that keeps nothing.
constexpr Headroom kNoHeadroom = Headroom::fixed(kUnityLevel);

}  // namespace

// uses-cert: stamp GOLD C753-5742-A665-C85F
Headroom headroomFor(OpenInputCount open, EqBoost boost)
{
    const int furtherInputs = std::max(open.value() - 1, 0);
    const auto excess =
        std::max(boost.value(), kFreeEqBoost) - kFreeEqBoost;
    const auto kept =
        kUnityLevel - kHeadroomPerInput * furtherInputs - excess;
    return Headroom::make(std::max(kept, HeadroomRange::kMin))
        .value_or(kNoHeadroom);
}

// uses-cert: stamp GOLD 5F6A-24AF-BEEE-E6F1
HeadroomOrder headroomOrder(Headroom current, Headroom next)
{
    if (next < current) {
        return HeadroomOrder::BeforeStrips;
    }
    return current < next ? HeadroomOrder::AfterStrips
                          : HeadroomOrder::Unchanged;
}

}  // namespace dsp::mixer
