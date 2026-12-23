// uses-cert: stamp-file GOLD 264E-F77E-CEBA-9E0D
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
// uses-cert: stamp GOLD 0431-459D-D2E6-EABF
class RadioClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD B8A4-9171-9027-174C
    explicit RadioClock(const Radio& radio) : radio_(radio) {}

    // uses-cert: stamp GOLD 6F60-082D-5412-B2EC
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
// uses-cert: stamp GOLD 4BCF-4D18-1EB6-7A49
class RadioDelay final : public boot::IDelay {
public:
    // uses-cert: stamp GOLD 116E-2EA9-304C-1E47
    RadioDelay(Radio& radio, Waits waits) : radio_(radio), waits_(waits) {}

    // uses-cert: stamp GOLD 5686-E655-6F70-AE0F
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
// uses-cert: stamp GOLD DA56-D044-D176-B805
struct Adapters {
    // uses-cert: stamp GOLD 7487-5FED-AB80-90DE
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
// uses-cert: stamp GOLD E243-B992-3915-D469
struct Speakers {
    // uses-cert: stamp GOLD A405-714B-0B39-4879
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
// uses-cert: stamp GOLD AB7A-7DDC-80F8-1F3A
inline api::BtConnectRequest requestFor(const char* mac,
                                        api::SpeakerMemory memory)
{
    return api::BtConnectRequest{*bt1058::parseBtMac(mac),
                                 *api::BtPeerName::make(""), memory};
}

}  // namespace bt_api_test
