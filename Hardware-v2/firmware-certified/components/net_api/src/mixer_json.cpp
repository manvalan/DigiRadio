// uses-cert: stamp-file GOLD 521F-8620-D78B-1BC9
/// @file
/// What the codecs of the mixer share.

#include "mixer_json.hpp"

#include <cmath>

#include "api/mixer_constants.hpp"
#include "api/mixer_keys.hpp"

namespace api {

// uses-cert: stamp GOLD 98F4-5342-BC8F-B3BF
FormattedNumber tenthsInDb(core::Level<core::ddB> level)
{
    using Tenth = core::ddB::Scale;
    return {static_cast<double>(level.value()) * Tenth::num / Tenth::den,
            NumberStyle::OneDecimal};
}

// uses-cert: stamp GOLD 00E1-3317-A272-7912
core::Level<core::ddB> levelFromDb(double db)
{
    using Tenth = core::ddB::Scale;
    const double tenths = std::clamp(db * Tenth::den / Tenth::num,
        -kMixerReadBoundDeciDb, kMixerReadBoundDeciDb);
    return core::Level<core::ddB>{
        static_cast<core::Level<core::ddB>::Rep>(std::lround(tenths))};
}

// uses-cert: stamp GOLD 2E06-D47E-5E08-B6EF
void addMeter(JsonBuilder& strip, dsp::MixerInput input,
              const std::optional<DspVuView>& meters)
{
    if (!meters) {
        strip.addNull(keys::kMeterDb);
        return;
    }
    const std::array<StereoLevel, dsp::kMixerStripCount> levels{
        meters->radio, meters->bluetooth, meters->esp32};
    const StereoLevel& level = levels[static_cast<std::size_t>(input)];
    JsonArrayBuilder pair;
    pair.addNumber({level.left.db, NumberStyle::OneDecimal});
    pair.addNumber({level.right.db, NumberStyle::OneDecimal});
    strip.addArray(keys::kMeterDb, pair);
}

}  // namespace api
