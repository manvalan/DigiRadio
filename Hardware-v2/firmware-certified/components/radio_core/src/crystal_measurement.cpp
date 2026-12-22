// uses-cert: stamp-file GOLD E5B8-ED92-96EE-0560
/// @file
/// The measure.

#include "radio/crystal_measurement.hpp"

#include "radio/crystal_math.hpp"

namespace radio {

// uses-cert: stamp GOLD 607B-D3E6-16C0-E6B4
CrystalMeasurement::CrystalMeasurement(RadioDesk& desk,
                                       const CrystalSettings& settings,
                                       IDelay& delay) noexcept
    : desk_(desk), sampler_(desk, delay), settings_(settings)
{
}

// uses-cert: stamp GOLD 6703-39C0-DAF3-BD4F
std::expected<CrystalProposal, XtalError> CrystalMeasurement::run(
    const command::MeasureCrystal& request)
{
    const Listening before = desk_.listening();
    if (before.isTuned() && request.policy == ListeningPolicy::Keep) {
        return std::unexpected(XtalError::Listening);
    }
    const OffsetResult measured = measureStations(request);
    const RestoreOutcome restore = desk_.restore(before);
    if (!measured) {
        return std::unexpected(measured.error());
    }
    const PowerUpParams current = settings_.powerUp();
    return proposeCrystal(current, *measured)
        .transform([&](const PowerUpParams& proposed) {
            return CrystalProposal{
                proposed, *measured,
                proposed == current ? ProposalKind::Unchanged
                                    : ProposalKind::Changes,
                request.second ? StationCount::Two : StationCount::One,
                restore};
        });
}

// uses-cert: stamp GOLD 4F21-AA50-593D-A344
OffsetResult CrystalMeasurement::measureStations(
    const command::MeasureCrystal& request)
{
    const OffsetResult first = sampler_.sample(request.first);
    if (!first || !request.second) {
        return first;
    }
    return sampler_.sample(*request.second).and_then(
        [&](core::Deviation<core::ppm> second) {
            return combineStations(*first, second);
        });
}

}  // namespace radio
