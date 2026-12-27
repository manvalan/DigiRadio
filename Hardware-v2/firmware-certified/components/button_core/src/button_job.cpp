// uses-cert: stamp-file GOLD 4918-77EF-940A-9A17
/// @file
/// Arming, lost edges and touches of the button.
#include "button/button_job.hpp"

#include <array>

#include "boot/boot_constants.hpp"

namespace button {

// uses-cert: stamp GOLD F91A-A4FF-4C4F-7A73
ButtonJob::ButtonJob(const ButtonJobPorts& ports) noexcept : ports_{ports}
{
}

// uses-cert: stamp GOLD 768B-EE12-9FC4-286B
void ButtonJob::start(const boot::IButton& key) noexcept
{
    key_.store(&key);
}

// uses-cert: stamp GOLD BF20-9A35-58DD-87AE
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

// uses-cert: stamp GOLD A588-068B-ADB1-E7A0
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

// uses-cert: stamp GOLD 490C-F59E-2EE3-F9C6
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

// uses-cert: stamp GOLD 02A6-D17F-6E9C-21E9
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

// uses-cert: stamp GOLD 915D-836F-24CE-A7C6
void ButtonJob::act(std::span<const Edge> edges, core::Instant<core::ms> now)
{
    const core::Instant<core::us> at{
        core::convertTo<core::us>(now.fromOrigin())};
    if (reader_.feed(edges, at) == ButtonGesture::Tap) {
        last_.store(ports_.toggle.onTap(now));
    }
}

// uses-cert: stamp GOLD 212E-34E8-78B5-DD82
void ButtonJob::count(Overflow overflow) noexcept
{
    if (overflow == Overflow::Yes) {
        ++overflows_;
    }
}

// uses-cert: stamp GOLD 75D1-C5BF-234E-76FB
ToggleOutcome ButtonJob::lastOutcome() const noexcept
{
    return last_.load();
}

// uses-cert: stamp GOLD F433-614D-DB98-4450
std::uint32_t ButtonJob::overflows() const noexcept
{
    return overflows_.load();
}

// uses-cert: stamp GOLD F886-3EC7-4BE3-2183
bool ButtonJob::armed() const noexcept
{
    return phase_.load() != Phase::Unarmed;
}

}  // namespace button
