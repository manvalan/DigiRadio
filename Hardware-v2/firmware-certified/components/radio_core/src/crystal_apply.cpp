// uses-cert: stamp-file GOLD BA85-8E0E-6574-7DE9
/// @file
/// The application of new values.

#include "radio/crystal_apply.hpp"

namespace radio {

namespace {

/// The values asked for, the ones in use where the request is empty.
// uses-cert: stamp GOLD A9CC-1018-9B33-5602
PowerUpParams merged(const command::ApplyCrystal& request,
                     const PowerUpParams& current) noexcept
{
    return {request.bias.value_or(current.bias),
            request.crystal.value_or(current.crystal),
            request.trim.value_or(current.trim),
            current.extras};
}

}  // namespace

// uses-cert: stamp GOLD 44E2-305F-9C0B-4A1B
CrystalApply::CrystalApply(RadioDesk& desk,
                           CrystalSettings& settings,
                           IXtalStore& store) noexcept
    : desk_(desk), settings_(settings), store_(store)
{
}

// uses-cert: stamp GOLD A6AF-AFC4-7421-823B
std::expected<ApplyReport, XtalError> CrystalApply::run(
    const command::ApplyCrystal& request)
{
    const Listening before = desk_.listening();
    const PowerUpParams next = merged(request, settings_.powerUp());
    if (const auto booted = tryBoot(next, before); !booted) {
        // The error of the boot is the answer; nothing was stored.
        static_cast<void>(desk_.restore(before));
        return std::unexpected(booted.error());
    }
    const PersistOutcome persisted = keep(next);
    return ApplyReport{next, persisted, desk_.restore(before)};
}

// uses-cert: stamp GOLD 76EF-6D11-63FB-A6C2
std::expected<void, XtalError> CrystalApply::tryBoot(
    const PowerUpParams& next, const Listening& before)
{
    const Band band =
        before.band == Band::Dab ? Band::Dab : Band::Fm;
    const ResolvedCrystal previous = settings_.current();
    settings_.tryOut(next);
    if (desk_.restart(band)) {
        return {};
    }
    settings_.restore(previous);
    // The values that worked are tried again; the restore of what played
    // reports the outcome.
    static_cast<void>(desk_.restart(band));
    return std::unexpected(XtalError::BootFailed);
}

// uses-cert: stamp GOLD CA8B-5C55-DCAB-FE24
PersistOutcome CrystalApply::keep(const PowerUpParams& next)
{
    if (!store_.save(next)) {
        return PersistOutcome::NotPersisted;
    }
    settings_.adopt(next);
    return PersistOutcome::Persisted;
}

}  // namespace radio
