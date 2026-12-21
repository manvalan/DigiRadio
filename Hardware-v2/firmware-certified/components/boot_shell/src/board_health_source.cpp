// uses-cert: stamp-file GOLD 0F5E-59B5-7A0D-ED54
/// @file
/// Assembly of the health report from its live and recorded sources.

#include "boot_shell/board_health_source.hpp"

#include "boot/safe_slot.hpp"

#include <cstdint>
#include <optional>

namespace boot_shell {

/// Keeps the sources; the slot facts start empty until a refresh.
// uses-cert: stamp GOLD 002C-6393-3BF4-C464
BoardHealthSource::BoardHealthSource(LiveSources live,
                                     RecordSources records) noexcept
    : live_(live), records_(records)
{
}

/// The report is the snapshot, the boot records and the last slot facts.
// uses-cert: stamp GOLD A80B-7712-13B5-8BB9
boot::HealthReport BoardHealthSource::report() const
{
    return boot::HealthReport{
        snapshot(), records_.history.lastReset(), abnormalCount(),
        historyError(),
        boot::SlotFacts{records_.slots.runningIndex(), facts_.runningContent,
                        facts_.safeSlotAvailable,
                        records_.safeReturn.get()},
        isConfirmed(),
        boot::RadioHealth{live_.radio.linkInfo(), live_.roaming.stats(),
                          live_.ble.get(), records_.credentials.get(),
                          records_.stack.get()}};
}

/// Describes the running slot, then looks for a safe image on the other one.
/// A slot that cannot be read leaves the previous facts in place.
// uses-cert: stamp GOLD 5C1E-4993-2641-DBF7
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
// uses-cert: stamp GOLD 912D-8A25-E8EC-F1ED
boot::HealthSnapshot BoardHealthSource::snapshot() const
{
    const std::uint32_t nowMs = live_.clock.nowMs();
    return boot::HealthSnapshot{nowMs, live_.wifi.isConnected(),
                                live_.http.isResponding(),
                                live_.tasks.anyStuck(nowMs),
                                historyHealth()};
}

/// A failed counter access of the boot is reported, never hidden.
// uses-cert: stamp GOLD 93F1-CF08-B6D1-2B79
boot::HistoryHealth BoardHealthSource::historyHealth() const
{
    if (records_.guard.historyError().has_value()) {
        return boot::HistoryHealth::Ok;
    }
    return boot::HistoryHealth::WriteFailed;
}

/// The count the history holds, or no value when the counter cannot be read.
// uses-cert: stamp GOLD 083A-B5A9-4BB6-4C74
std::optional<std::uint8_t> BoardHealthSource::abnormalCount() const
{
    const auto counted = records_.history.abnormalCount();
    if (!counted.has_value()) {
        return std::nullopt;
    }
    return counted.value();
}

/// The first failed access of the boot history, or no value when none failed.
// uses-cert: stamp GOLD 6318-18A4-07FB-853E
std::optional<boot::HistoryError> BoardHealthSource::historyError() const
{
    const auto outcome = records_.guard.historyError();
    if (outcome.has_value()) {
        return std::nullopt;
    }
    return outcome.error();
}

/// Confirmed exactly when the running image is in the Valid state.
// uses-cert: stamp GOLD 47D1-FA4E-3F7E-6495
bool BoardHealthSource::isConfirmed() const
{
    return records_.image.runningState() == boot::BootImageState::Valid;
}

}  // namespace boot_shell
