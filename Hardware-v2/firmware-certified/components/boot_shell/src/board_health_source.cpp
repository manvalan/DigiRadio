// uses-cert: stamp-file GOLD A71F-8CF4-454E-85BA
/// @file
/// Assembly of the health report from its live and recorded sources.

#include "boot_shell/board_health_source.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"

#include <cstdint>

namespace boot_shell {

/// Keeps the sources; the slot facts start empty until a refresh.
// uses-cert: stamp GOLD C0C9-A0AA-8DA8-218A
BoardHealthSource::BoardHealthSource(LiveSources live,
                                     RecordSources records) noexcept
    : live_(live), records_(records)
{
}

/// The report is the snapshot, the boot records and the last slot facts.
// uses-cert: stamp GOLD BA58-014D-1DCA-DFFF
boot::HealthReport BoardHealthSource::report() const
{
    return boot::HealthReport{snapshot(), records_.history.lastReset(),
                              abnormalCountShown(),
                              records_.slots.runningIndex(),
                              facts_.runningContent,
                              facts_.safeSlotAvailable,
                              isConfirmed()};
}

/// Describes the running slot, then looks for a safe image on the other one.
/// A slot that cannot be read leaves the previous facts in place.
// uses-cert: stamp GOLD D64F-96F1-A822-90FA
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
// uses-cert: stamp GOLD 5700-253F-7B46-6500
boot::HealthSnapshot BoardHealthSource::snapshot() const
{
    const std::uint32_t nowMs = live_.clock.nowMs();
    return boot::HealthSnapshot{nowMs, live_.wifi.isConnected(),
                                live_.http.isResponding(),
                                live_.tasks.anyStuck(nowMs),
                                historyHealth()};
}

/// A failed counter access of the boot is reported, never hidden.
// uses-cert: stamp GOLD 9CB5-62D6-8070-4C10
boot::HistoryHealth BoardHealthSource::historyHealth() const
{
    if (records_.guard.historyError().has_value()) {
        return boot::HistoryHealth::Ok;
    }
    return boot::HistoryHealth::WriteFailed;
}

/// A counter that cannot be read is shown at the limit, the same value the
/// guard treats it as, so the report never shows a count the boot did not
/// act on.
// uses-cert: stamp GOLD CABE-E6C4-F749-00BA
std::uint8_t BoardHealthSource::abnormalCountShown() const
{
    return records_.history.abnormalCount().value_or(
        boot::kMaxAbnormalResets);
}

/// Confirmed exactly when the running image is in the Valid state.
// uses-cert: stamp GOLD ABE9-9D6D-8793-AC25
bool BoardHealthSource::isConfirmed() const
{
    return records_.image.runningState() == boot::BootImageState::Valid;
}

}  // namespace boot_shell
