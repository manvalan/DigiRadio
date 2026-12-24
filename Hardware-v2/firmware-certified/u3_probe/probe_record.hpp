// uses-cert: stamp-file GOLD 74CB-7112-C75C-3765
/// @file
/// What the probes of U3 found, kept for the health card.
#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

#include "probe_constants.hpp"
#include "storage/jedec_id.hpp"

namespace u3probe {

/// The pad of DO as the chip holds it just before a read.
// uses-cert: stamp GOLD 4748-EE42-6DBF-6F8C
struct PadState {
    /// MCU_SEL of its IO_MUX register.
    std::uint8_t function;
    /// FUN_IE.
    bool inputEnabled;
    /// FUN_WPU.
    bool pullUp;
    /// FUN_WPD.
    bool pullDown;
    /// GPIO routed to the Q input of the SPI host; -1 when the signal
    /// bypasses the GPIO matrix.
    int routedFrom;
};

/// The answer of one probe.
// uses-cert: stamp GOLD 0E29-2F8A-855B-9152
struct ProbeResult {
    /// Its letter.
    char label;
    /// 0 when it read; else the esp_err_t that stopped it.
    std::int32_t error;
    /// Status register 1.
    std::uint8_t status;
    /// The three ID bytes.
    storage::JedecId id;
    /// The pad of DO.
    PadState pad;
};

/// The results of one run. One task writes them and then publishes; any
/// task may ask after that.
// uses-cert: stamp GOLD AEF5-B4EA-AC3F-008E
class ProbeRecord {
public:
    /// Keeps the result of one probe; a place out of range is ignored.
    /// Call it only before publish().
    // uses-cert: stamp GOLD AF09-AC3D-B8BF-2CE5
    void keep(std::size_t place, const ProbeResult& result) noexcept
    {
        if (place < results_.size()) {
            results_[place] = result;
        }
    }

    /// Makes the results readable.
    // uses-cert: stamp GOLD 7A5A-A186-7C4A-BD02
    void publish() noexcept
    {
        published_.store(true, std::memory_order_release);
    }

    /// True once every result may be read.
    // uses-cert: stamp GOLD 507D-8C16-82CD-8E20
    [[nodiscard]] bool published() const noexcept
    {
        return published_.load(std::memory_order_acquire);
    }

    /// The results, to be read only when published().
    // uses-cert: stamp GOLD 3905-6C26-C9EF-2B51
    [[nodiscard]] const std::array<ProbeResult, kProbeCount>& results()
        const noexcept
    {
        return results_;
    }

private:
    std::array<ProbeResult, kProbeCount> results_{};
    std::atomic<bool> published_{false};
};

}  // namespace u3probe
