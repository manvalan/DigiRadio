// uses-cert: stamp-file GOLD 8B5F-F28B-C3CC-F86E
/// @file
/// The headroom rule of the v6 mixer.

#include "dsp/headroom_rule.hpp"

#include <algorithm>

namespace dsp::mixer {

namespace {

/// The headroom that keeps nothing.
constexpr Headroom kNoHeadroom = Headroom::fixed(kUnityLevel);

/// The room a boost of the equalizer asks for.
// uses-cert: stamp GOLD DB5C-B19D-3C07-D295
core::Level<core::ddB> roomForBoost(EqBoost boost)
{
    return boost.value() > kFreeEqBoost ? boost.value() - kEqBoostCredit
                                        : kUnityLevel;
}

}  // namespace

// uses-cert: stamp GOLD 1B19-D81C-F12B-8D72
Headroom headroomFor(OpenInputCount open, EqBoost boost)
{
    const int furtherInputs = std::max(open.value() - 1, 0);
    const auto kept = kUnityLevel - kHeadroomPerInput * furtherInputs -
                      roomForBoost(boost);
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
