// uses-cert: stamp-file GOLD F53F-1C11-5D45-58D8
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

// uses-cert: stamp GOLD 5B4D-F1E6-490F-F2D3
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
