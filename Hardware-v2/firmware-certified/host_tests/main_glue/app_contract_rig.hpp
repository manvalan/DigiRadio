// uses-cert: stamp-file GOLD 1AA7-1D55-A42E-94C7
/// @file
/// The volume flow of the app over what main/ composes: the audio profile
/// route, the recording port, the DSP ports and the DSP task on a fake chip.
#pragma once

#include <string>
#include <string_view>
#include <thread>

#include "api/audio_endpoint.hpp"
#include "api/command_gate.hpp"
#include "api/route_paths.hpp"
#include "dsp/audio_constants.hpp"
#include "dsp/path_constants.hpp"
#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/dsp_sound.hpp"
#include "dsp_ports/mixer_adapter.hpp"
#include "dsp_ports/mute_adapter.hpp"
#include "dsp_ports/source_route_adapter.hpp"
#include "dsp_ports/volume_adapter.hpp"
#include "dsp_ports/task_thread.hpp"
#include "main_glue/app_contract_constants.hpp"
#include "main_glue/main_glue_rig.hpp"
#include "task_bench.hpp"

namespace app_test {

/// The supply, on since the first power-on.
// uses-cert: stamp GOLD DA06-4CBE-574B-283F
class SupplyOn final : public svc::IAnalogStatus {
public:
    /// Always on.
    // uses-cert: stamp GOLD 64FD-9022-54E1-AFB4
    bool analogOn() const override { return true; }

    /// The first power-on.
    // uses-cert: stamp GOLD 79F9-021F-3A6B-30D0
    core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first().next();
    }
};

/// The mute of the DSP, counted.
// uses-cert: stamp GOLD C2EB-79F8-78F9-0738
class CountedMute final : public svc::IMute {
public:
    /// The mute must outlive this.
    // uses-cert: stamp GOLD C424-6AD4-2EE7-CA45
    explicit CountedMute(svc::IMute& inner) : inner_(inner) {}

    /// Counts and mutes.
    // uses-cert: stamp GOLD D068-3BBB-B214-423A
    std::expected<void, svc::SourceError> mute() override
    {
        ++mutes;
        return inner_.mute();
    }

    /// Unmutes.
    // uses-cert: stamp GOLD E1AD-3976-26C3-DB8B
    std::expected<void, svc::SourceError> unmute() override
    {
        return inner_.unmute();
    }

    /// Times muted.
    int mutes{0};

private:
    svc::IMute& inner_;
};

/// The ports of the services over the DSP task.
// uses-cert: stamp GOLD DA63-B914-AA93-964B
struct DspPorts {
    /// The mailbox must outlive the ports.
    // uses-cert: stamp GOLD FA53-28E5-E491-853C
    explicit DspPorts(dsp::AudioMailbox& mailbox)
        : volume(mailbox), mute(mailbox), route(mailbox)
    {
    }

    dsp_ports::VolumeAdapter volume;
    dsp_ports::MuteAdapter mute;
    dsp_ports::SourceRouteAdapter route;
};

/// The DSP side of main/: the task on a fake chip and its ports.
// uses-cert: stamp GOLD 4F23-5257-B8B0-3FC4
struct Chip {
    /// Ticks once and then keeps ticking in its own thread.
    // uses-cert: stamp GOLD E4C3-9257-70C5-F80A
    Chip()
    {
        holdMixerAsShipped();
        bench.task.tick();
        thread = std::jthread(dsp_ports::test::runTask,
                              std::ref(bench.task));
    }

    /// Every trim at unity and the output open, as the program ships.
    // uses-cert: stamp GOLD 2BA2-B3FF-0D58-38EB
    void holdMixerAsShipped()
    {
        for (const auto& trim : dsp::kTrimCells) {
            for (const dsp::CellAddress cell : trim) {
                bench.preload(dsp::addressOf(cell), dsp::test::kUnityCell);
            }
        }
        bench.preload(dsp::kOutputMuteCells.left, dsp::kMuteOpen);
        bench.preload(dsp::kOutputMuteCells.right, dsp::kMuteOpen);
    }

    dsp::test::TaskBench bench;
    dsp_ports::DspSound sound{bench.mailbox, bench.snapshot};
    dsp_ports::AudioControlAdapter audio{bench.mailbox, bench.snapshot,
                                         sound};
    DspPorts ports{bench.mailbox};
    CountedMute mute{ports.mute};
    SupplyOn supply;
    std::jthread thread;
};

/// What main/ gives the services: the board and the DSP ports.
// uses-cert: stamp GOLD 21ED-6BAF-C3C4-D2DF
inline firmware::ServicesSideParts partsOf(glue_test::Board& board,
                                           Chip& chip, svc::IMute& mute)
{
    return {board.nvs, chip.supply, chip.ports.route, mute,
            chip.ports.volume, board.tuner, board.delay};
}

/// The radio as the app reaches it; the NVS of the board outlives it.
// uses-cert: stamp GOLD D99A-66F5-313F-9B7A
struct AppRadio {
    /// Composes and loads, as at a start.
    // uses-cert: stamp GOLD 7317-1E35-B23D-9BD9
    explicit AppRadio(glue_test::Board& board)
        : clock(board.clock),
          side(partsOf(board, chip, chip.mute)),
          mixer({chip.bench.mailbox, chip.bench.snapshot,
                 side.listening.selector, side.library.playback}),
          ports({board.tuner, chip.audio, side, board.clock, mixer})
    {
        static_cast<void>(firmware::loadServices(side));
    }

    /// Runs the services loop for that many rounds.
    // uses-cert: stamp GOLD 5DE7-A7FC-A073-00DA
    void run(int rounds)
    {
        for (int round = 0; round < rounds; ++round) {
            side.jobs.list.tick(clock.time);
            clock.time = clock.time + glue_test::kRound;
        }
    }

    /// GET /api/audio/profile.
    // uses-cert: stamp GOLD 185A-AA65-1753-34BA
    boot::HttpResponse get()
    {
        return profile.handle(
            {boot::HttpMethod::Get, api::kAudioProfilePath, {}});
    }

    /// PUT /api/audio/profile.
    // uses-cert: stamp GOLD 03D0-17A1-D015-3709
    boot::HttpResponse put(const std::string& body)
    {
        return profile.handle(
            {boot::HttpMethod::Put, api::kAudioProfilePath, body});
    }

    glue_test::FakeUptime& clock;
    Chip chip;
    firmware::ServicesSide side;
    dsp_ports::MixerAdapter mixer;
    firmware::ListenerPorts ports;
    api::HttpCommandGate gate;
    api::AudioProfileEndpoint profile{ports.audio, gate};
};

/// The body with the object of that member replaced.
// uses-cert: stamp GOLD 6C42-816C-CEEE-0230
inline std::string withObject(std::string body, std::string_view name,
                              const std::string& object)
{
    const std::string key = '"' + std::string(name) + "\":";
    const auto from = body.find(key) + key.size();
    const auto to = body.find('}', from) + 1;
    return body.replace(from, to - from, object);
}

/// What the app sends back: the profile it got, with its master volume and
/// the enhancements at zero.
// uses-cert: stamp GOLD C80D-23EA-59DF-F70A
inline std::string appBody(const std::string& got, const std::string& db)
{
    const std::string master =
        R"({"left_db":)" + db + R"(,"right_db":)" + db + "}";
    return withObject(
        withObject(got, "master", master), "enhancements",
        R"({"stereo_level":0,"bass_level":0,"voice_clean":false})");
}

/// The volume the radio has saved, or will save, in dB.
// uses-cert: stamp GOLD 96AA-3C65-B6B0-4E4A
inline double savedDb(const AppRadio& radio)
{
    using Tenth = core::ddB::Scale;
    const auto level =
        radio.side.library.playback.current().volume().value().value();
    return static_cast<double>(level * Tenth::num) / Tenth::den;
}

/// The master volume GET shows.
// uses-cert: stamp GOLD A1C0-23A6-99AC-86A5
inline double shownDb(AppRadio& radio)
{
    const auto now = radio.ports.audio.profile();
    return now ? now->master.leftDb : 0;
}

}  // namespace app_test
