// uses-cert: stamp-file GOLD F78A-20B4-4FA4-DF73
/// @file
/// Loading and delayed writing of the active state.

#include "dsp_ports/active_sound_store.hpp"

#include "dsp/active_sound_record.hpp"
#include "dsp_ports/sound_store_constants.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 11F3-66FB-A6F6-1CB2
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

// uses-cert: stamp GOLD 58EC-77F2-B0A2-4BE9
dsp::ActiveSoundState ActiveSoundStore::state() const
{
    const std::lock_guard lock(mutex_);
    return state_;
}

// uses-cert: stamp GOLD 363C-92E4-3006-3A2B
std::expected<void, ActiveSoundError> ActiveSoundStore::take(
    const dsp::ActiveSoundState& state, core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    if (!mayBeWrittenOver(status_.load)) {
        return std::unexpected(ActiveSoundError::ReadOnly);
    }
    if (startsAWrite(state)) {
        state_ = state;
        dirtySince_ = now;
    }
    return {};
}

// uses-cert: stamp GOLD B61B-CF5B-B93A-89F8
bool ActiveSoundStore::startsAWrite(const dsp::ActiveSoundState& state) const
{
    // Over a corrupt record even the state already held has to be written,
    // and choosing it again must not put that write off.
    return state_ != state || (!stored_ && !dirtySince_);
}

// uses-cert: stamp GOLD C90A-7050-6D48-4B6E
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

// uses-cert: stamp GOLD 1051-14FD-EEA4-699E
ActiveSoundStatus ActiveSoundStore::status() const
{
    const std::lock_guard lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 69F8-D4D2-5129-126B
void ActiveSoundStore::reloadIfFailed(core::Instant<core::ms> now)
{
    if (status().load != StoredCondition::ReadFailed ||
        now - attemptAt_ < kActiveSoundReloadDelay) {
        return;
    }
    attemptAt_ = now;
    load();
}

// uses-cert: stamp GOLD 32A5-F62F-3431-E466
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

// uses-cert: stamp GOLD 5F14-8CF2-4B38-9565
void ActiveSoundStore::retryLater(core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    status_.write = ActiveWrite::Failed;
    dirtySince_ = now;
}

// uses-cert: stamp GOLD 5521-359E-47D6-DBD3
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
