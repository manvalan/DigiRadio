// uses-cert: stamp-file GOLD 9707-C3FD-FB77-7FE1
/// @file
/// The routings of the v6 mixer as cross gains.

#include "dsp/routing_matrix.hpp"

#include "dsp/audio_constants.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/routing_constants.hpp"

namespace dsp::mixer {

namespace {

constexpr CrossGain kNone = CrossGain::fixed(kShareOfNone);
constexpr CrossGain kHalf = CrossGain::fixed(kShareOfHalf);
constexpr CrossGain kWhole = CrossGain::fixed(kShareOfWhole);

constexpr StereoCross kStraight{kWhole, kNone, kNone, kWhole};
constexpr StereoCross kSwapped{kNone, kWhole, kWhole, kNone};
constexpr StereoCross kMono{kHalf, kHalf, kHalf, kHalf};
constexpr StereoCross kLeftOnBoth{kWhole, kNone, kWhole, kNone};
constexpr StereoCross kRightOnBoth{kNone, kWhole, kNone, kWhole};

}  // namespace

// uses-cert: stamp GOLD 1D37-2EC1-F469-BDAD
ParamWord crossWord(CrossGain gain)
{
    const double linear = static_cast<double>(gain.value().value()) /
                          core::percent::Scale::den;
    // A share of the whole is finite: the conversion cannot be refused.
    return ParamWord{toFixed824(linear).value_or(kMuteClosed)};
}

// uses-cert: stamp GOLD CB2F-C945-9BCF-546D
StereoCross crossOf(StereoRouting routing)
{
    switch (routing) {
    case StereoRouting::Stereo:
        break;
    case StereoRouting::Swapped:
        return kSwapped;
    case StereoRouting::Mono:
        return kMono;
    case StereoRouting::LeftOnly:
        return kLeftOnBoth;
    case StereoRouting::RightOnly:
        return kRightOnBoth;
    }
    return kStraight;
}

}  // namespace dsp::mixer
