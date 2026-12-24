// uses-cert: stamp-file GOLD E05F-AA65-D7BF-1A6C
/// @file
/// Arming, lost edges and touches of the button.
#include "button/button_job.hpp"

#include <array>

#include "boot/boot_constants.hpp"

namespace button {

// uses-cert: stamp GOLD 2765-ED61-B8B3-8374
ButtonJob::ButtonJob(IEdgeSource& edges, PowerToggle& toggle) noexcept
    : edges_{edges}, toggle_{toggle}
{
}

// uses-cert: stamp GOLD 5F74-E9D1-E185-1F6D
void ButtonJob::start(const boot::IButton& key) noexcept
{
    key_.store(&key);
}

// uses-cert: stamp GOLD 18DE-C63D-141A-B892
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

// uses-cert: stamp GOLD 5E1B-AE83-7CB1-B36C
void ButtonJob::arm(core::Instant<core::ms> now)
{
    const boot::IButton* key = key_.load();
    if (key == nullptr || now.fromOrigin() < boot::kRecoveryWindow ||
        key->read() != boot::ButtonLevel::Released) {
        return;
    }
    if (edges_.arm()) {
        phase_ = Phase::Reading;
    }
}

// uses-cert: stamp GOLD CB03-239D-C372-75F3
void ButtonJob::waitForRelease()
{
    std::array<Edge, kEdgeSlots> taken{};
    const EdgeBatch batch = edges_.drain(taken);
    count(batch.overflow);
    if (batch.count == 0 && batch.overflow == Overflow::No &&
        key_.load()->read() == boot::ButtonLevel::Released) {
        phase_ = Phase::Reading;
    }
}

// uses-cert: stamp GOLD 81B9-9844-BBB8-A282
void ButtonJob::read(core::Instant<core::ms> now)
{
    std::array<Edge, kEdgeSlots> taken{};
    const EdgeBatch batch = edges_.drain(taken);
    count(batch.overflow);
    if (batch.overflow == Overflow::Yes) {
        reader_.discard();
        phase_ = Phase::WaitingRelease;
        return;
    }
    act({taken.data(), batch.count}, now);
}

// uses-cert: stamp GOLD DE6E-DCFF-5D53-F67C
void ButtonJob::act(std::span<const Edge> edges, core::Instant<core::ms> now)
{
    const core::Instant<core::us> at{
        core::convertTo<core::us>(now.fromOrigin())};
    if (reader_.feed(edges, at) == ButtonGesture::Tap) {
        last_.store(toggle_.onTap(now));
    }
}

// uses-cert: stamp GOLD C237-D998-359A-D018
void ButtonJob::count(Overflow overflow) noexcept
{
    if (overflow == Overflow::Yes) {
        ++overflows_;
    }
}

// uses-cert: stamp GOLD 1191-D826-65F7-2C01
ToggleOutcome ButtonJob::lastOutcome() const noexcept
{
    return last_.load();
}

// uses-cert: stamp GOLD 35B3-6F04-AB05-1294
std::uint32_t ButtonJob::overflows() const noexcept
{
    return overflows_.load();
}

}  // namespace button
