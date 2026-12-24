// uses-cert: stamp-file GOLD F73E-FBBA-4E47-90BC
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
#include "dsp_ports/audio_control_adapter.hpp"
#include "dsp_ports/dsp_sound.hpp"
#include "dsp_ports/mute_adapter.hpp"
#include "dsp_ports/source_route_adapter.hpp"
#include "dsp_ports/volume_adapter.hpp"
#include "dsp_ports/task_thread.hpp"
#include "main_glue/app_contract_constants.hpp"
#include "main_glue/main_glue_rig.hpp"
#include "task_bench.hpp"

namespace app_test {

/// The supply, on since the first power-on.
// uses-cert: stamp GOLD C143-3AF6-2EC6-E30A
class SupplyOn final : public svc::IAnalogStatus {
public:
    /// Always on.
    // uses-cert: stamp GOLD F5CD-00E7-9E88-7B44
    bool analogOn() const override { return true; }

    /// The first power-on.
    // uses-cert: stamp GOLD 5484-8141-063B-66A8
    core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first().next();
    }
};

/// The mute of the DSP, counted.
// uses-cert: stamp GOLD E3E8-748C-B5F8-63BE
class CountedMute final : public svc::IMute {
public:
    /// The mute must outlive this.
    // uses-cert: stamp GOLD AC6D-4492-9045-6D37
    explicit CountedMute(svc::IMute& inner) : inner_(inner) {}

    /// Counts and mutes.
    // uses-cert: stamp GOLD FBDE-3146-D84F-3621
    std::expected<void, svc::SourceError> mute() override
    {
        ++mutes;
        return inner_.mute();
    }

    /// Unmutes.
    // uses-cert: stamp GOLD 0D78-D71B-73A5-48C7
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
// uses-cert: stamp GOLD F1AD-D0DF-7883-FD72
struct DspPorts {
    /// The mailbox must outlive the ports.
    // uses-cert: stamp GOLD 5DBA-4ED1-0B1E-FDD7
    explicit DspPorts(dsp::AudioMailbox& mailbox)
        : volume(mailbox), mute(mailbox), route(mailbox)
    {
    }

    dsp_ports::VolumeAdapter volume;
    dsp_ports::MuteAdapter mute;
    dsp_ports::SourceRouteAdapter route;
};

/// The DSP side of main/: the task on a fake chip and its ports.
// uses-cert: stamp GOLD 8464-258E-82C6-ED5E
struct Chip {
    /// Ticks once and then keeps ticking in its own thread.
    // uses-cert: stamp GOLD 5B40-7C0A-C35C-E5E6
    Chip()
    {
        bench.task.tick();
        thread = std::jthread(dsp_ports::test::runTask,
                              std::ref(bench.task));
    }

    dsp::test::TaskBench bench;
    dsp_ports::DspSound sound{bench.mailbox, bench.snapshot};
    dsp_ports::AudioControlAdapter audio{bench.mailbox, bench.snapshot,
                                         sound};
    DspPorts ports{bench.mailbox};
    SupplyOn supply;
    std::jthread thread;
};

/// What main/ gives the services: the board and the DSP ports.
// uses-cert: stamp GOLD D0CF-BAA4-9127-2E7E
inline firmware::ServicesSideParts partsOf(glue_test::Board& board,
                                           Chip& chip, svc::IMute& mute)
{
    return {board.nvs, chip.supply, chip.ports.route, mute,
            chip.ports.volume, board.tuner, board.delay};
}

/// The radio as the app reaches it; the NVS of the board outlives it.
// uses-cert: stamp GOLD 2962-B00A-0C73-E09A
struct AppRadio {
    /// Composes and loads, as at a start.
    // uses-cert: stamp GOLD 9FF0-8653-51C4-3D48
    explicit AppRadio(glue_test::Board& board)
        : clock(board.clock),
          side(partsOf(board, chip, mute)),
          ports({board.tuner, chip.audio, side, board.clock})
    {
        static_cast<void>(firmware::loadServices(side));
    }

    /// Runs the services loop for that many rounds.
    // uses-cert: stamp GOLD BAAB-BFD0-C271-9D04
    void run(int rounds)
    {
        for (int round = 0; round < rounds; ++round) {
            side.jobs.list.tick(clock.time);
            clock.time = clock.time + glue_test::kRound;
        }
    }

    /// GET /api/audio/profile.
    // uses-cert: stamp GOLD CA61-810A-ADAC-F7FC
    boot::HttpResponse get()
    {
        return profile.handle(
            {boot::HttpMethod::Get, api::kAudioProfilePath, {}});
    }

    /// PUT /api/audio/profile.
    // uses-cert: stamp GOLD 1DA8-59CF-A07B-5731
    boot::HttpResponse put(const std::string& body)
    {
        return profile.handle(
            {boot::HttpMethod::Put, api::kAudioProfilePath, body});
    }

    glue_test::FakeUptime& clock;
    Chip chip;
    CountedMute mute{chip.ports.mute};
    firmware::ServicesSide side;
    firmware::ListenerPorts ports;
    api::HttpCommandGate gate;
    api::AudioProfileEndpoint profile{ports.audio, gate};
};

/// The body with the object of that member replaced.
// uses-cert: stamp GOLD 7F86-5EB3-D3EA-4DF4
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
// uses-cert: stamp GOLD 6A51-4EFB-B1DE-59BA
inline std::string appBody(const std::string& got, const std::string& db)
{
    const std::string master =
        R"({"left_db":)" + db + R"(,"right_db":)" + db + "}";
    return withObject(
        withObject(got, "master", master), "enhancements",
        R"({"stereo_level":0,"bass_level":0,"voice_clean":false})");
}

/// The volume the radio has saved, or will save, in dB.
// uses-cert: stamp GOLD 1BDA-FB3A-CDFF-B284
inline double savedDb(const AppRadio& radio)
{
    using Tenth = core::ddB::Scale;
    const auto level =
        radio.side.library.playback.current().volume().value().value();
    return static_cast<double>(level * Tenth::num) / Tenth::den;
}

/// The master volume GET shows.
// uses-cert: stamp GOLD 5164-E8F1-E1B7-EF67
inline double shownDb(AppRadio& radio)
{
    const auto now = radio.ports.audio.profile();
    return now ? now->master.leftDb : 0;
}

}  // namespace app_test
