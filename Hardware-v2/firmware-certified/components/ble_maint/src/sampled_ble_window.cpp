// uses-cert: stamp-file GOLD 8439-6BCA-32D4-E5B6
/// @file
/// The window sampled on the BLE task.

#include "ble_maint/sampled_ble_window.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 156B-7D64-90BA-B22D
SampledBleWindow::SampledBleWindow(const BleWindowSources& sources,
                                   core::Instant<core::ms> bootAt) noexcept
    : sources_(sources), policy_(bootAt)
{
}

// uses-cert: stamp GOLD 6304-3AD7-4D89-9F54
void SampledBleWindow::sample(core::Instant<core::ms> now)
{
    const LinkState link =
        sources_.station.isConnected() ? LinkState::Up : LinkState::Down;
    policy_.observe(LinkSample{link, sources_.gate.session(), now});
    sources_.cell.publish(WindowReport{policy_.decision(), policy_.cycles()});
}

// uses-cert: stamp GOLD 177E-A8A9-70DB-3AB3
WindowDecision SampledBleWindow::decision() const
{
    return policy_.decision();
}

}  // namespace ble_maint
