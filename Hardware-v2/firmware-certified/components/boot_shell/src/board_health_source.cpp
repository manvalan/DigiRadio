// uses-cert: stamp-file GOLD 6D8F-DA1D-45FE-FB71
/// @file
/// Assembly of the health report from its live and recorded sources.

#include "boot_shell/board_health_source.hpp"

#include "boot/safe_slot.hpp"

#include <cstdint>
#include <optional>

namespace boot_shell {

/// Keeps the sources; the slot facts start empty until a refresh.
// uses-cert: stamp GOLD 266C-0140-27F9-B651
BoardHealthSource::BoardHealthSource(LiveSources live,
                                     RecordSources records) noexcept
    : live_(live), records_(records)
{
}

/// The report is the snapshot, the boot records and the last slot facts.
// uses-cert: stamp GOLD 2045-978D-D54C-5A6F
boot::HealthReport BoardHealthSource::report() const
{
    return boot::HealthReport{
        snapshot(), records_.history.lastReset(), abnormalCount(),
        historyError(),
        boot::SlotFacts{records_.slots.runningIndex(), facts_.runningContent,
                        facts_.safeSlotAvailable},
        isConfirmed()};
}

/// Describes the running slot, then looks for a safe image on the other one.
/// A slot that cannot be read leaves the previous facts in place.
// uses-cert: stamp GOLD C6F4-3DCE-D090-6BD9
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
    facts_ = SlotFacts{running->content(), safe->has_value()};
    return {};
}

/// Uptime from the clock, the link and the server, the stuck flag from the
/// heartbeats and the history flag from the guard.
// uses-cert: stamp GOLD 9BF2-D7CC-D6B5-0E9D
boot::HealthSnapshot BoardHealthSource::snapshot() const
{
    const std::uint32_t nowMs = live_.clock.nowMs();
    return boot::HealthSnapshot{nowMs, live_.wifi.isConnected(),
                                live_.http.isResponding(),
                                live_.tasks.anyStuck(nowMs),
                                historyHealth()};
}

/// A failed counter access of the boot is reported, never hidden.
// uses-cert: stamp GOLD 43E5-3255-0B27-FCE1
boot::HistoryHealth BoardHealthSource::historyHealth() const
{
    if (records_.guard.historyError().has_value()) {
        return boot::HistoryHealth::Ok;
    }
    return boot::HistoryHealth::WriteFailed;
}

/// The count the history holds, or no value when the counter cannot be read.
// uses-cert: stamp GOLD F3CA-FA5C-7515-923F
std::optional<std::uint8_t> BoardHealthSource::abnormalCount() const
{
    const auto counted = records_.history.abnormalCount();
    if (!counted.has_value()) {
        return std::nullopt;
    }
    return counted.value();
}

/// The first failed access of the boot history, or no value when none failed.
// uses-cert: stamp GOLD 663B-A2E6-AD4B-2D66
std::optional<boot::HistoryError> BoardHealthSource::historyError() const
{
    const auto outcome = records_.guard.historyError();
    if (outcome.has_value()) {
        return std::nullopt;
    }
    return outcome.error();
}

/// Confirmed exactly when the running image is in the Valid state.
// uses-cert: stamp GOLD 627A-D614-29D8-4029
bool BoardHealthSource::isConfirmed() const
{
    return records_.image.runningState() == boot::BootImageState::Valid;
}

}  // namespace boot_shell
