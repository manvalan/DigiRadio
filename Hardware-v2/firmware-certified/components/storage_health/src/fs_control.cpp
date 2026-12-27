// uses-cert: stamp-file GOLD A2A8-B563-2809-3C93
/// @file
/// Each refusal of the service as the format route names it.
#include "storage_health/fs_control.hpp"

#include <array>
#include <utility>

namespace storage_health {
namespace {

/// The refusal of the route for each refusal of the service, in the order
/// of storage::FsRequestError.
constexpr std::array kRefusalOf{
    api::FsFormatRefusal::NotAPerson,  api::FsFormatRefusal::Unavailable,
    api::FsFormatRefusal::VolumeMounted, api::FsFormatRefusal::AlreadyRunning,
    api::FsFormatRefusal::OtaInProgress, api::FsFormatRefusal::BatteryLow};

static_assert(kRefusalOf.size() ==
              std::to_underlying(storage::FsRequestError::BatteryLow) + 1);

/// The refusal of the route for a refusal of the service.
// uses-cert: stamp GOLD A72F-C6CD-DE81-2199
api::FsFormatRefusal refusalOf(storage::FsRequestError why) noexcept
{
    return kRefusalOf[std::to_underlying(why)];
}

}  // namespace

// uses-cert: stamp GOLD 6E81-681D-AC79-5430
std::expected<void, api::FsFormatRefusal> FsControl::requestFormat(
    const platform::ExplicitCommand& command)
{
    return service_.requestFormat(command).transform_error(refusalOf);
}

}  // namespace storage_health
