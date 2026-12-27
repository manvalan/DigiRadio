// uses-cert: stamp-file GOLD EEA9-9B7E-7D5A-70C2
/// @file
/// Arming, lost edges and touches of the button.
#include "button/button_job.hpp"

#include <array>
#include <tuple>

#include "boot/boot_constants.hpp"

namespace button {

namespace {

/// Whether a press that began then cannot be the recovery hold: only one
/// begun at kRecoverySamplingLimit from the boot or later asks the sleep.
// uses-cert: stamp GOLD 2EF2-37D4-0B65-64E3
bool begunAfterRecovery(
    const std::optional<core::Instant<core::us>>& began) noexcept
{
    return began && began->fromOrigin() >=
                        core::convertTo<core::us>(
                            boot::kRecoverySamplingLimit);
}

}  // namespace

// uses-cert: stamp GOLD CADE-30EA-B3DF-A7FC
ButtonJob::ButtonJob(const ButtonJobPorts& ports) noexcept : ports_{ports}
{
}

// uses-cert: stamp GOLD B3AA-F807-8BF0-0DA7
void ButtonJob::start(const boot::IButton& key) noexcept
{
    key_.store(&key);
}

// uses-cert: stamp GOLD AE4A-E05A-CDD2-A3F5
void ButtonJob::tick(core::Instant<core::ms> now)
{
    if (phase_ == Phase::Unarmed) {
        arm(now);
    } else if (phase_ == Phase::WaitingRelease) {
        waitForRelease();
    } else {
        read(now);
    }
}

// uses-cert: stamp GOLD 04F3-ADFC-90E7-7A5E
void ButtonJob::arm(core::Instant<core::ms> now)
{
    const boot::IButton* key = key_.load();
    if (key == nullptr || now.fromOrigin() < boot::kRecoveryWindow ||
        key->read() != boot::ButtonLevel::Released) {
        return;
    }
    if (ports_.edges.arm()) {
        phase_ = Phase::Reading;
    }
}

// uses-cert: stamp GOLD 2E3B-63CB-4F92-2908
void ButtonJob::waitForRelease()
{
    std::array<Edge, kEdgeSlots> taken{};
    const EdgeBatch batch = ports_.edges.drain(taken);
    count(batch.overflow);
    if (batch.count == 0 && batch.overflow == Overflow::No &&
        key_.load()->read() == boot::ButtonLevel::Released) {
        phase_ = Phase::Reading;
    }
}

// uses-cert: stamp GOLD 5D2D-9022-1D5B-DCC7
void ButtonJob::read(core::Instant<core::ms> now)
{
    std::array<Edge, kEdgeSlots> taken{};
    const EdgeBatch batch = ports_.edges.drain(taken);
    count(batch.overflow);
    if (batch.overflow == Overflow::Yes) {
        reader_.discard();
        phase_ = Phase::WaitingRelease;
        return;
    }
    act({taken.data(), batch.count}, now);
}

// uses-cert: stamp GOLD EE83-3CC1-51F0-BE0D
void ButtonJob::act(std::span<const Edge> edges, core::Instant<core::ms> now)
{
    const core::Instant<core::us> at{
        core::convertTo<core::us>(now.fromOrigin())};
    const ButtonGesture gesture = reader_.feed(edges, at);
    if (gesture == ButtonGesture::Tap) {
        last_.store(ports_.toggle.onTap(now));
    } else if (gesture == ButtonGesture::Long &&
               begunAfterRecovery(reader_.lastPressedAt())) {
        // The owner of the sleep keeps a refusal for health.
        std::ignore = ports_.sleep.ask(now);
    }
}

// uses-cert: stamp GOLD 606E-4066-8A18-3D96
void ButtonJob::count(Overflow overflow) noexcept
{
    if (overflow == Overflow::Yes) {
        ++overflows_;
    }
}

// uses-cert: stamp GOLD 4255-9ACF-C191-89AC
ToggleOutcome ButtonJob::lastOutcome() const noexcept
{
    return last_.load();
}

// uses-cert: stamp GOLD A03D-3EB7-494A-4FA1
std::uint32_t ButtonJob::overflows() const noexcept
{
    return overflows_.load();
}

// uses-cert: stamp GOLD 9DF3-B6AF-19B8-11FF
bool ButtonJob::armed() const noexcept
{
    return phase_.load() != Phase::Unarmed;
}

}  // namespace button
