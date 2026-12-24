// uses-cert: stamp-file GOLD 10CD-5AC8-6557-FD2F
/// @file
/// The following port over its box.

#include "radio_api/af_follow_adapter.hpp"

namespace radio_api {

namespace {

static_assert(api::kMaxDabReturnMinutes == radio::kDabReturnMaxMinutes,
              "the HTTP range and the radio range of the return must agree");

/// The two enumerations list their values in opposite order: by name only.
// uses-cert: stamp GOLD 479C-3AA8-24CC-92D2
api::AfFollow followViewOf(radio::AfFollow follow) noexcept
{
    return follow == radio::AfFollow::Enabled ? api::AfFollow::Enabled
                                              : api::AfFollow::Disabled;
}

/// The settings of a request as the radio takes them.
// uses-cert: stamp GOLD 5AF2-ED77-AE22-505B
radio::AfChange changeOf(const api::AfSettings& settings)
{
    radio::AfChange change{};
    if (settings.follow) {
        change.follow = *settings.follow == api::AfFollow::Enabled
                            ? radio::AfFollow::Enabled
                            : radio::AfFollow::Disabled;
    }
    if (settings.dabReturn) {
        const auto minutes = settings.dabReturn->value().value();
        change.back = *radio::DabReturnInterval::make(
            static_cast<std::uint32_t>(minutes));
    }
    return change;
}

/// The last change in FM.
// uses-cert: stamp GOLD 0044-C959-26A9-27E1
std::optional<api::AfHop> hopViewOf(const std::optional<radio::FmHop>& hop)
{
    if (!hop) {
        return std::nullopt;
    }
    return api::AfHop{hop->from.frequency(), hop->to.frequency()};
}

/// The return to DAB as the port answers it.
// uses-cert: stamp GOLD 124E-1C29-8F49-8CCD
api::DabReturnState returnViewOf(const radio::AfSettingsNow& settings,
                                 const radio::AfStats& stats)
{
    const bool onFm = stats.fallback == radio::FallbackState::OnFmFallback;
    return {.interval = api::DabReturnInterval::make(
                            core::Delay<svc::minute>{settings.back.minutes()})
                            .value(),
            .fallback = onFm ? api::FmFallback::OnFm : api::FmFallback::None,
            .returns = stats.counters.dabReturns};
}

}  // namespace

// uses-cert: stamp GOLD 9029-4E8B-6242-A8DA
std::expected<api::AfStatsView, api::PortFailure> AfFollowAdapter::stats()
    const
{
    if (!analog_.analogOn()) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    const radio::AfSettingsNow settings = box_.settings();
    const radio::AfStats stats = box_.stats();
    const radio::AfCounters& counted = stats.counters;
    return api::AfStatsView{
        .follow = followViewOf(settings.follow),
        .fm = {counted.hunts, counted.switches},
        .last = hopViewOf(stats.last),
        .dab = {counted.dabHunts, counted.dabSwitches},
        .back = returnViewOf(settings, stats)};
}

// uses-cert: stamp GOLD C3AC-DA5C-3EBA-48FF
std::expected<void, api::PortFailure> AfFollowAdapter::apply(
    const api::AfSettings& settings)
{
    if (!analog_.analogOn()) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    const auto applied = box_.apply(changeOf(settings));
    if (applied) {
        return {};
    }
    return std::unexpected(applied.error() == radio::AfStoreError::Unavailable
                               ? api::PortFailure::Unavailable
                               : api::PortFailure::StoreFailed);
}

}  // namespace radio_api
