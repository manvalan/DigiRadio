// uses-cert: stamp-file GOLD 0650-5C81-E066-0193
/// @file
/// From the values of the installer to their names.

#include "recovery_shell/health_install_report.hpp"

#include <cstddef>
#include <utility>

#include "recovery_shell/install_report_constants.hpp"

namespace recovery_shell {

namespace {

static_assert(kStageNames.size() ==
              std::to_underlying(recovery::InstallStage::Retrying) + 1);
static_assert(kRefusalNames.size() ==
              std::to_underlying(recovery::InstallRefusal::Backup) + 1);
static_assert(kSlotNames.size() ==
              std::to_underlying(boot::SlotContent::Safe) + 1);

/// The name at the position of the value.
template <typename Enum, std::size_t Count>
// uses-cert: stamp GOLD ED53-C560-525E-9CDF
std::string_view nameOf(const std::array<std::string_view, Count>& names,
                        Enum value) noexcept
{
    return names[static_cast<std::size_t>(std::to_underlying(value))];
}

}  // namespace

// uses-cert: stamp GOLD 3516-BA48-0125-8B99
void HealthInstallReport::onInstall(const InstallSnapshot& snapshot)
{
    boot::InstallStatus status;
    status.stage = nameOf(kStageNames, snapshot.stage);
    if (snapshot.last) {
        status.last = nameOf(kRefusalNames, *snapshot.last);
    }
    if (snapshot.slot) {
        status.slot = nameOf(kSlotNames, *snapshot.slot);
    }
    cell_.set(status);
}

}  // namespace recovery_shell
