// uses-cert: stamp-file GOLD 3421-3D57-3404-8357
/// @file
/// Arming, lost edges and touches of the button.
#include "button/button_job.hpp"

#include <array>

#include "boot/boot_constants.hpp"

namespace button {

// uses-cert: stamp GOLD 4340-C2A3-1795-2B61
ButtonJob::ButtonJob(IEdgeSource& edges, PowerToggle& toggle) noexcept
    : edges_{edges}, toggle_{toggle}
{
}

// uses-cert: stamp GOLD 5BCA-DC2F-5D8E-192B
void ButtonJob::start(const boot::IButton& key) noexcept
{
    key_.store(&key);
}

// uses-cert: stamp GOLD 65E9-A008-25F7-5C11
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

// uses-cert: stamp GOLD 1B2C-F980-E05C-839D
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

// uses-cert: stamp GOLD 8373-5F70-4BEB-C1B1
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

// uses-cert: stamp GOLD C461-8E7F-A9B3-A994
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

// uses-cert: stamp GOLD 1E07-82E4-69C9-18DB
void ButtonJob::act(std::span<const Edge> edges, core::Instant<core::ms> now)
{
    const core::Instant<core::us> at{
        core::convertTo<core::us>(now.fromOrigin())};
    if (reader_.feed(edges, at) == ButtonGesture::Tap) {
        last_.store(toggle_.onTap(now));
    }
}

// uses-cert: stamp GOLD 9ABC-E14E-7FEC-75BF
void ButtonJob::count(Overflow overflow) noexcept
{
    if (overflow == Overflow::Yes) {
        ++overflows_;
    }
}

// uses-cert: stamp GOLD 71C6-8E90-F770-8542
ToggleOutcome ButtonJob::lastOutcome() const noexcept
{
    return last_.load();
}

// uses-cert: stamp GOLD F1B5-6B8A-6060-EBE7
std::uint32_t ButtonJob::overflows() const noexcept
{
    return overflows_.load();
}

// uses-cert: stamp GOLD B419-73E0-1C82-4414
bool ButtonJob::armed() const noexcept
{
    return phase_.load() != Phase::Unarmed;
}

}  // namespace button
