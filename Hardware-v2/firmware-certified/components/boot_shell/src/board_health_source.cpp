// uses-cert: stamp-file GOLD 0B96-4570-A47E-3616
/// @file
/// Assembly of the health report from its live and recorded sources.

#include "boot_shell/board_health_source.hpp"

#include "boot/safe_slot.hpp"

#include <cstdint>
#include <optional>

namespace boot_shell {

/// Keeps the sources; the slot facts start empty until a refresh.
// uses-cert: stamp GOLD 699C-BA31-A6C0-5294
BoardHealthSource::BoardHealthSource(LiveSources live,
                                     RecordSources records) noexcept
    : live_(live), records_(records)
{
}

/// The report is the snapshot, the boot records and the last slot facts, with
/// the safe image as the installer left it.
// uses-cert: stamp GOLD 98B8-3551-81AA-3D25
boot::HealthReport BoardHealthSource::report() const
{
    return boot::HealthReport{
        snapshot(), records_.history.lastReset(), abnormalCount(),
        historyError(),
        boot::SlotFacts{records_.slots.runningIndex(), facts_.runningContent,
                        records_.install.get().safeImageStands().value_or(
                            facts_.safeSlotAvailable)},
        isConfirmed(),
        boot::RadioHealth{
            linkNow(), live_.wifiStatus.read().roaming,
            live_.ble.get(), records_.credentials.get(),
            {records_.stack.get(), records_.stack.attempts(),
             records_.stack.appServer(), records_.stack.eventLoop()},
                             live_.ble.stackFailuresInARow(),
            live_.wifiStatus.read().origin}};
}

/// With the stack down the Wi-Fi driver is not asked: there is no link.
// uses-cert: stamp GOLD B145-3943-A7CF-0B07
std::optional<boot::LinkInfo> BoardHealthSource::linkNow() const
{
    if (!boot::NetworkUpGate{records_.stack}.isOpen()) {
        return std::nullopt;
    }
    return live_.radio.linkInfo();
}

/// Describes the running slot, then looks for a safe image on the other one.
/// A slot that cannot be read leaves the previous facts in place.
// uses-cert: stamp GOLD 6CCA-76E5-C374-CF3A
std::expected<void, boot::BootError> BoardHealthSource::refreshSlotFacts()
{
    const auto running =
        records_.slots.describe(records_.slots.runningIndex());
    if (!running) {
        return std::unexpected(boot::BootError::SlotReadFailed);
    }
    const auto safe = boot::findRestorableSafeSlot(records_.slots);
    if (!safe) {
        return std::unexpected(safe.error());
    }
    facts_ = ShellSlotFacts{running->content(), safe->has_value()};
    return {};
}

/// Uptime from the clock, the link and the server, the stuck flag from the
/// heartbeats and the history flag from the guard.
// uses-cert: stamp GOLD 05C1-78EB-A147-18F9
boot::HealthSnapshot BoardHealthSource::snapshot() const
{
    const core::Instant<core::ms> now = live_.clock.now();
    return boot::HealthSnapshot{now, live_.wifi.isConnected(),
                                live_.http.isResponding(),
                                live_.tasks.anyStuck(now),
                                historyHealth()};
}

/// A failed counter access of the boot is reported, never hidden.
// uses-cert: stamp GOLD 8746-912C-20CF-FDD8
boot::HistoryHealth BoardHealthSource::historyHealth() const
{
    if (records_.guard.historyError().has_value()) {
        return boot::HistoryHealth::Ok;
    }
    return boot::HistoryHealth::WriteFailed;
}

/// The count the history holds, or no value when the counter cannot be read.
// uses-cert: stamp GOLD 3DDD-78C2-881B-1697
std::optional<std::uint8_t> BoardHealthSource::abnormalCount() const
{
    const auto counted = records_.history.abnormalCount();
    if (!counted.has_value()) {
        return std::nullopt;
    }
    return counted.value();
}

/// The first failed access of the boot history, or no value when none failed.
// uses-cert: stamp GOLD 49C4-60CC-6048-AF2A
std::optional<boot::HistoryError> BoardHealthSource::historyError() const
{
    const auto outcome = records_.guard.historyError();
    if (outcome.has_value()) {
        return std::nullopt;
    }
    return outcome.error();
}

/// Confirmed exactly when the running image is in the Valid state.
// uses-cert: stamp GOLD AB81-7A0F-EEE8-5F8A
bool BoardHealthSource::isConfirmed() const
{
    return records_.image.runningState() == boot::BootImageState::Valid;
}

}  // namespace boot_shell
