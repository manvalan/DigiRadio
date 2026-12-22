// uses-cert: stamp-file GOLD FB7A-1F8D-4121-79B4
/// @file
/// The application of new values.

#include "radio/crystal_apply.hpp"

namespace radio {

namespace {

/// The values asked for, the ones in use where the request is empty.
// uses-cert: stamp GOLD 74B5-A2FC-734E-E3EA
PowerUpParams merged(const command::ApplyCrystal& request,
                     const PowerUpParams& current) noexcept
{
    return {request.bias.value_or(current.bias),
            request.crystal.value_or(current.crystal),
            request.trim.value_or(current.trim)};
}

}  // namespace

// uses-cert: stamp GOLD E2BA-01CA-69BA-23AE
CrystalApply::CrystalApply(RadioDesk& desk,
                           CrystalSettings& settings,
                           IXtalStore& store) noexcept
    : desk_(desk), settings_(settings), store_(store)
{
}

// uses-cert: stamp GOLD 0BB0-C3EF-0080-EA6F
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

// uses-cert: stamp GOLD A54E-3752-E78C-C070
std::expected<void, XtalError> CrystalApply::tryBoot(
    const PowerUpParams& next, const Listening& before)
{
    const Band band =
        before.band == RadioBand::Dab ? Band::Dab : Band::Fm;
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

// uses-cert: stamp GOLD B6B1-618C-F491-51D1
PersistOutcome CrystalApply::keep(const PowerUpParams& next)
{
    if (!store_.save(next)) {
        return PersistOutcome::NotPersisted;
    }
    settings_.adopt(next);
    return PersistOutcome::Persisted;
}

}  // namespace radio
