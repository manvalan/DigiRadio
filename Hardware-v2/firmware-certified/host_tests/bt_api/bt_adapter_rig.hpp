// uses-cert: stamp-file GOLD E85B-75CD-3750-802D
/// @file
/// The adapters over a radio with a fake module.
#pragma once

#include <thread>

#include "boot_shell/nvs_namespaces.hpp"
#include "bt1058/bt_speaker_lines.hpp"
#include "bt_api/bt_control_adapter.hpp"
#include "bt_api/bt_discovery_adapter.hpp"
#include "bt_api/bt_job_client.hpp"
#include "bt_api/bt_speaker_adapter.hpp"
#include "bt_api/bt_state_adapter.hpp"
#include "bt_instants.hpp"
#include "bt_speaker_module.hpp"
#include "fake_esp_nvs_api.hpp"

namespace bt_api_test {

/// The time of the radio.
// uses-cert: stamp GOLD FDEF-60AF-8532-0CCE
class RadioClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 8F91-255D-3A4D-F205
    explicit RadioClock(const Radio& radio) : radio_(radio) {}

    // uses-cert: stamp GOLD 595B-4CB3-3830-72B5
    core::Instant<core::ms> now() const override
    {
        return bt1058_test::at(radio_.nowPublished.load());
    }

private:
    const Radio& radio_;
};

/// Who moves the radio while an adapter waits.
enum class Waits { Turn, Yield };

/// A wait that moves the radio, or leaves it to its own thread.
// uses-cert: stamp GOLD 9C45-D031-F378-E0B9
class RadioDelay final : public boot::IDelay {
public:
    // uses-cert: stamp GOLD 51F1-73E7-1A74-76CF
    RadioDelay(Radio& radio, Waits waits) : radio_(radio), waits_(waits) {}

    // uses-cert: stamp GOLD C44C-C3E8-2EEE-9266
    void wait(core::Delay<core::ms> duration) override
    {
        longest = std::max(longest, duration);
        if (waits_ == Waits::Turn) {
            radio_.turn();
        } else {
            std::this_thread::yield();
        }
    }

    /// The longest single wait asked.
    core::Delay<core::ms> longest{0};

private:
    Radio& radio_;
    Waits waits_;
};

/// Every adapter of the radio, wired as main will.
// uses-cert: stamp GOLD CC12-9E97-2EE5-705D
struct Adapters {
    // uses-cert: stamp GOLD 52DF-1C8C-7EED-1206
    explicit Adapters(Radio& radio, Waits waits = Waits::Turn)
        : clock(radio), delay(radio, waits),
          client(radio.jobs(), clock, delay),
          state(radio.board().cell, radio.board().link, radio.jobs()),
          control({radio.board().pairRequest, radio.jobs()}, radio.board().cell)
    {
    }

    RadioClock clock;
    RadioDelay delay;
    bt_api::BtJobClient client;
    bt_api::BtStateAdapter state;
    bt_api::BtControlAdapter control;
};

/// The saved speaker and the discovery over the adapters.
// uses-cert: stamp GOLD 5D54-46AA-781A-8511
struct Speakers {
    // uses-cert: stamp GOLD 643B-715D-2D09-9520
    explicit Speakers(Adapters& adapters)
        : store(nvs, boot_shell::kBluetoothNamespace),
          saved(store, adapters.client), discovery(adapters.client, saved)
    {
    }

    boot_shell_test::FakeEspNvsApi nvs;
    bt_api::BtSpeakerNvsStore store;
    bt_api::BtSpeakerAdapter saved;
    bt_api::BtDiscoveryAdapter discovery;
};

/// A request to connect the speaker of this address.
// uses-cert: stamp GOLD 108E-27F5-A8B5-E28C
inline api::BtConnectRequest requestFor(const char* mac,
                                        api::SpeakerMemory memory)
{
    return api::BtConnectRequest{*bt1058::parseBtMac(mac),
                                 *api::BtPeerName::make(""), memory};
}

}  // namespace bt_api_test
