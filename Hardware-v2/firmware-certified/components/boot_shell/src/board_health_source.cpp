// uses-cert: stamp-file GOLD 881B-EEA7-C621-6106
/// @file
/// Assembly of the health report from its live and recorded sources.

#include "boot_shell/board_health_source.hpp"

#include "boot/safe_slot.hpp"

#include <cstdint>
#include <optional>

namespace boot_shell {

/// Keeps the sources; the slot facts start empty until a refresh.
// uses-cert: stamp GOLD DF88-7600-68E3-C07A
BoardHealthSource::BoardHealthSource(LiveSources live,
                                     RecordSources records) noexcept
    : live_(live), records_(records)
{
}

/// The report is the snapshot, the boot records and the last slot facts, with
/// the safe image as the installer left it.
// uses-cert: stamp GOLD 3BA0-18EF-A218-0369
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
            live_.radio.linkInfo(), live_.wifiStatus.read().roaming,
            live_.ble.get(), records_.credentials.get(),
            {records_.stack.get(), records_.stack.attempts(),
             records_.stack.appServer()},
                             live_.ble.stackFailuresInARow(),
            live_.wifiStatus.read().origin}};
}

/// Describes the running slot, then looks for a safe image on the other one.
/// A slot that cannot be read leaves the previous facts in place.
// uses-cert: stamp GOLD D073-8ADB-FE07-C58B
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
// uses-cert: stamp GOLD F2A1-EBD7-AE64-682D
boot::HealthSnapshot BoardHealthSource::snapshot() const
{
    const core::Instant<core::ms> now = live_.clock.now();
    return boot::HealthSnapshot{now, live_.wifi.isConnected(),
                                live_.http.isResponding(),
                                live_.tasks.anyStuck(now),
                                historyHealth()};
}

/// A failed counter access of the boot is reported, never hidden.
// uses-cert: stamp GOLD 7EFA-80D2-6A3A-9AA6
boot::HistoryHealth BoardHealthSource::historyHealth() const
{
    if (records_.guard.historyError().has_value()) {
        return boot::HistoryHealth::Ok;
    }
    return boot::HistoryHealth::WriteFailed;
}

/// The count the history holds, or no value when the counter cannot be read.
// uses-cert: stamp GOLD 77A0-BD18-3902-E456
std::optional<std::uint8_t> BoardHealthSource::abnormalCount() const
{
    const auto counted = records_.history.abnormalCount();
    if (!counted.has_value()) {
        return std::nullopt;
    }
    return counted.value();
}

/// The first failed access of the boot history, or no value when none failed.
// uses-cert: stamp GOLD BF75-FFA7-C8EF-D2B9
std::optional<boot::HistoryError> BoardHealthSource::historyError() const
{
    const auto outcome = records_.guard.historyError();
    if (outcome.has_value()) {
        return std::nullopt;
    }
    return outcome.error();
}

/// Confirmed exactly when the running image is in the Valid state.
// uses-cert: stamp GOLD D3FF-5932-3548-FD87
bool BoardHealthSource::isConfirmed() const
{
    return records_.image.runningState() == boot::BootImageState::Valid;
}

}  // namespace boot_shell
