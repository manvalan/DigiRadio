// uses-cert: stamp-file GOLD A871-4D29-F9B3-5C38
/// @file
/// Compact status endpoint: renders the compact status on each GET.

#include "ble_maint/compact_status_endpoint.hpp"

#include <array>
#include <cstddef>
#include <utility>

#include "ble_maint/compact_status.hpp"
#include "boot/endpoint_response.hpp"

namespace ble_maint {

namespace {

/// What the status says of each state of the Bluetooth module, in the order of
/// BtStatus.
constexpr auto kBtStates = std::to_array<SubsystemState>({
    SubsystemState::Absent,  // NotStarted
    SubsystemState::Absent,  // AnalogOff
    SubsystemState::NotRun,  // Resetting
    SubsystemState::NotRun,  // WaitingModule
    SubsystemState::NotRun,  // WaitingDsp
    SubsystemState::NotRun,  // Configuring
    SubsystemState::Passed,  // Ready
    SubsystemState::Failed,  // NoAnswer
    SubsystemState::Failed,  // SettingsNotPersisted
    SubsystemState::Failed,  // SettingsRefused
    SubsystemState::Failed,  // RoleUnsupported
    SubsystemState::Absent,  // Stopped
});

static_assert(kBtStates.size() ==
              std::to_underlying(boot::BtStatus::Stopped) + 1);

/// The state shown for the module; absent for a value outside the enum.
// uses-cert: stamp GOLD F9FF-69F0-4A5E-E911
SubsystemState btStateOf(boot::BtStatus status) noexcept
{
    const auto index = static_cast<std::size_t>(std::to_underlying(status));
    return index < kBtStates.size() ? kBtStates[index]
                                    : SubsystemState::Absent;
}

}  // namespace

// uses-cert: stamp GOLD 63D6-B542-1E5F-3D5F
CompactStatusEndpoint::CompactStatusEndpoint(
    const boot::IHealthSource& source, boot::BuildInfo build,
    const boot::BtStatusCell& bt,
    const boot::SafeReturnStatusCell& safeReturn)
    : source_(source), build_(std::move(build)), bt_(bt),
      safeReturn_(safeReturn)
{
}

// uses-cert: stamp GOLD 6DFD-3AB4-DDD3-66CA
boot::HttpResponse CompactStatusEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method != boot::HttpMethod::Get) {
        return boot::notServedResponse();
    }
    const SubsystemStates subsystems{.bt = btStateOf(bt_.get())};
    return boot::HttpResponse{
        boot::HttpStatus::Ok,
        renderCompactStatus(source_.report(),
                            CompactExtras{build_.firmware, subsystems,
                                          safeReturn_.get()})};
}

}  // namespace ble_maint
