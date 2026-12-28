// uses-cert: stamp-file GOLD 4AAA-F170-907C-D442
/// @file
/// The measure.

#include "radio/crystal_measurement.hpp"

#include "radio/crystal_math.hpp"

namespace radio {

// uses-cert: stamp GOLD 035E-319E-D0E2-F25D
CrystalMeasurement::CrystalMeasurement(RadioDesk& desk,
                                       const CrystalSettings& settings,
                                       IDelay& delay) noexcept
    : desk_(desk), sampler_(desk, delay), settings_(settings)
{
}

// uses-cert: stamp GOLD 4F73-E9E6-5D0A-9976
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
    return proposalOf(settings_.powerUp(), *measured,
                      request.second ? StationCount::Two
                                     : StationCount::One)
        .transform([&](CrystalProposal proposal) {
            proposal.restore = restore;
            return proposal;
        });
}

// uses-cert: stamp GOLD A25B-DA15-C0A4-7C7F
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
