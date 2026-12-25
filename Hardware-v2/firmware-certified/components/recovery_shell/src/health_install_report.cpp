// uses-cert: stamp-file GOLD A43E-1C05-35BC-3CAA
/// @file
/// From the values of the installer to their names.

#include "recovery_shell/health_install_report.hpp"

#include <cstddef>
#include <utility>

#include "recovery_shell/install_report_constants.hpp"

namespace recovery_shell {

namespace {

static_assert(kRefusalNames.size() ==
              std::to_underlying(recovery::InstallRefusal::Deadline) + 1);
/// The name at the position of the value.
template <typename Enum, std::size_t Count>
// uses-cert: stamp GOLD ED53-C560-525E-9CDF
std::string_view nameOf(const std::array<std::string_view, Count>& names,
                        Enum value) noexcept
{
    return names[static_cast<std::size_t>(std::to_underlying(value))];
}

/// What the card says of the slot, once it has been read.
// uses-cert: stamp GOLD 7047-ABED-DBE2-C000
boot::CardSlot cardSlot(boot::SlotContent content) noexcept
{
    switch (content) {
    case boot::SlotContent::Production:
        return boot::CardSlot::Production;
    case boot::SlotContent::Safe:
        return boot::CardSlot::Safe;
    case boot::SlotContent::Empty:
        break;
    }
    return boot::CardSlot::Empty;
}

}  // namespace

// uses-cert: stamp GOLD 7B48-2095-8D88-F6A5
void HealthInstallReport::onInstall(const InstallSnapshot& snapshot)
{
    boot::InstallStatus status;
    status.stage = snapshot.stage;
    if (snapshot.last) {
        status.last = nameOf(kRefusalNames, *snapshot.last);
    }
    if (snapshot.slot) {
        status.slot = cardSlot(*snapshot.slot);
    }
    cell_.set(status);
}

}  // namespace recovery_shell
