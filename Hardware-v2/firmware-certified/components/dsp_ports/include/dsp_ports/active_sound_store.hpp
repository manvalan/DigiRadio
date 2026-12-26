// uses-cert: stamp-file GOLD BBB7-D461-8AE9-1B9D
/// @file
/// The active sound state in RAM, written to storage only after a quiet
/// time, like the profiles.
#pragma once

#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>

#include "core/point.hpp"
#include "dsp/active_sound_state.hpp"
#include "dsp_ports/stored_record.hpp"
#include "svc/key_value_store.hpp"

namespace dsp_ports {

/// How the last write went.
enum class ActiveWrite : std::uint8_t { None, Written, Failed };

/// The last load and the last write, as health can show them.
// uses-cert: stamp GOLD 721D-6C32-6346-DA1F
struct ActiveSoundStatus {
    /// Of the last load.
    StoredCondition load = StoredCondition::Unread;
    /// Of the last write.
    ActiveWrite write = ActiveWrite::None;
};

/// Why a state was not recorded.
enum class ActiveSoundError : std::uint8_t {
    /// Not loaded, unreadable, or written by a newer firmware.
    ReadOnly,
};

/// Keeps the active state without wearing the flash. Any task may call it;
/// one task alone ticks it. The store is used outside the lock.
// uses-cert: stamp GOLD 2D63-CD98-E446-6ABF
class ActiveSoundStore {
public:
    /// The factory state, not writable until a load. The store must outlive
    /// this one.
    // uses-cert: stamp GOLD 6223-6B20-870B-46A0
    explicit ActiveSoundStore(svc::IKeyValueStore& store) : store_(store) {}

    /// Takes the stored state, or the factory one when none can be taken;
    /// the status says why. Never writes.
    void load();

    /// The active state.
    [[nodiscard]] dsp::ActiveSoundState state() const;

    /// Takes the state at once; it is written later.
    [[nodiscard]] std::expected<void, ActiveSoundError> take(
        const dsp::ActiveSoundState& state, core::Instant<core::ms> now);

    /// Writes a change quiet for long enough, and reads again after a failed
    /// read. A failed write is tried again after the delay.
    void tick(core::Instant<core::ms> now);

    /// The last load and the last write.
    [[nodiscard]] ActiveSoundStatus status() const;

private:
    /// Whether taking the state starts the quiet time of a write. The lock
    /// must be held.
    [[nodiscard]] bool startsAWrite(const dsp::ActiveSoundState& state) const;

    /// Loads again when the last read failed and the delay has passed.
    void reloadIfFailed(core::Instant<core::ms> now);

    /// The state to write at this instant, if any.
    [[nodiscard]] std::optional<dsp::ActiveSoundState> dueSnapshot(
        core::Instant<core::ms> now);

    /// Records a failed write, to be tried again after the delay.
    void retryLater(core::Instant<core::ms> now);

    /// Records that the snapshot is what is stored now.
    void settle(const dsp::ActiveSoundState& written);

    svc::IKeyValueStore& store_;
    dsp::ActiveSoundState state_{dsp::kFactoryActiveSound};
    std::optional<dsp::ActiveSoundState> stored_;
    std::optional<core::Instant<core::ms>> dirtySince_;
    core::Instant<core::ms> attemptAt_{core::Delay<core::ms>{0}};
    ActiveSoundStatus status_;
    mutable std::mutex mutex_;
};

}  // namespace dsp_ports
