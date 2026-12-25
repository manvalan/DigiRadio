// uses-cert: stamp-file GOLD 08BA-E52B-028B-9F69
/// @file
/// Loading and delayed writing of the active state.

#include "dsp_ports/active_sound_store.hpp"

#include "dsp/active_sound_record.hpp"
#include "dsp_ports/sound_store_constants.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD B461-3573-277F-ED88
void ActiveSoundStore::load()
{
    const auto found = readRecord<dsp::ActiveSoundState>(
        store_, svc::StoreKey::ActiveSound, &dsp::ActiveSoundRecord::decode);
    const std::lock_guard lock(mutex_);
    state_ = found.value.value_or(dsp::kFactoryActiveSound);
    // What a corrupt record holds is unknown: any change replaces it.
    stored_ = found.condition == StoredCondition::Corrupt
                  ? std::nullopt
                  : std::optional<dsp::ActiveSoundState>(state_);
    dirtySince_.reset();
    status_.load = found.condition;
}

// uses-cert: stamp GOLD EAA8-578D-D37C-5B32
dsp::ActiveSoundState ActiveSoundStore::state() const
{
    const std::lock_guard lock(mutex_);
    return state_;
}

// uses-cert: stamp GOLD 8F5B-7A33-74C4-3302
std::expected<void, ActiveSoundError> ActiveSoundStore::take(
    const dsp::ActiveSoundState& state, core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    if (!mayBeWrittenOver(status_.load)) {
        return std::unexpected(ActiveSoundError::ReadOnly);
    }
    if (state_ != state) {
        state_ = state;
        dirtySince_ = now;
    }
    return {};
}

// uses-cert: stamp GOLD 1DAC-2BA0-7168-6E66
void ActiveSoundStore::tick(core::Instant<core::ms> now)
{
    reloadIfFailed(now);
    const auto snapshot = dueSnapshot(now);
    if (!snapshot) {
        return;
    }
    if (!store_.write(svc::StoreKey::ActiveSound,
                      dsp::ActiveSoundRecord::encode(*snapshot))) {
        retryLater(now);
        return;
    }
    settle(*snapshot);
}

// uses-cert: stamp GOLD D970-A1A0-E2D5-B12A
ActiveSoundStatus ActiveSoundStore::status() const
{
    const std::lock_guard lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 1787-5E83-5CD4-F41C
void ActiveSoundStore::reloadIfFailed(core::Instant<core::ms> now)
{
    if (status().load != StoredCondition::ReadFailed ||
        now - attemptAt_ < kActiveSoundReloadDelay) {
        return;
    }
    attemptAt_ = now;
    load();
}

// uses-cert: stamp GOLD EAA4-F0E8-CA6B-F09F
std::optional<dsp::ActiveSoundState> ActiveSoundStore::dueSnapshot(
    core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    if (!dirtySince_ || now - *dirtySince_ < kActiveSoundWriteDelay) {
        return std::nullopt;
    }
    if (stored_ == state_) {
        dirtySince_.reset();
        return std::nullopt;
    }
    return state_;
}

// uses-cert: stamp GOLD 6533-0372-B174-5AA7
void ActiveSoundStore::retryLater(core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    status_.write = ActiveWrite::Failed;
    dirtySince_ = now;
}

// uses-cert: stamp GOLD 9494-9A4D-659D-53A0
void ActiveSoundStore::settle(const dsp::ActiveSoundState& written)
{
    const std::lock_guard lock(mutex_);
    status_.write = ActiveWrite::Written;
    stored_ = written;
    // A change made during the write is still to be written.
    if (state_ == written) {
        dirtySince_.reset();
    }
}

}  // namespace dsp_ports
