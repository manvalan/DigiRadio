// uses-cert: stamp-file GOLD 4371-4E85-5C47-9E14
/// @file
/// Assembly of the health report from its live and recorded sources.

#include "boot_shell/board_health_source.hpp"

#include "boot/safe_slot.hpp"

#include <cstdint>

namespace boot_shell {

/// Keeps the sources; the slot facts start empty until a refresh.
// uses-cert: stamp GOLD 84F6-3F09-D8EE-CD17
BoardHealthSource::BoardHealthSource(LiveSources live,
                                     RecordSources records) noexcept
    : live_(live), records_(records)
{
}

/// The report is the snapshot, the boot records and the last slot facts.
// uses-cert: stamp GOLD D86D-2A83-6CA0-8B63
boot::HealthReport BoardHealthSource::report() const
{
    return boot::HealthReport{snapshot(), records_.history.lastReset(),
                              records_.history.abnormalCount(),
                              records_.slots.runningIndex(),
                              facts_.runningContent,
                              facts_.safeSlotAvailable,
                              records_.guard.hasBeenStable()};
}

/// Describes the running slot, then looks for a safe image on the other one.
/// A slot that cannot be read leaves the previous facts in place.
// uses-cert: stamp GOLD 8A70-714B-697E-A8EA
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
// uses-cert: stamp GOLD A164-F262-2A12-4403
boot::HealthSnapshot BoardHealthSource::snapshot() const
{
    const std::uint32_t nowMs = live_.clock.nowMs();
    return boot::HealthSnapshot{nowMs, live_.wifi.isConnected(),
                                live_.http.isResponding(),
                                live_.tasks.anyStuck(nowMs),
                                historyHealth()};
}

/// A failed last write of the counter is reported, never hidden.
// uses-cert: stamp GOLD 8C6D-1E04-E5A0-DC53
boot::HistoryHealth BoardHealthSource::historyHealth() const
{
    if (records_.guard.historyError().has_value()) {
        return boot::HistoryHealth::Ok;
    }
    return boot::HistoryHealth::WriteFailed;
}

}  // namespace boot_shell
