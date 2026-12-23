// uses-cert: stamp-file GOLD B7AA-4135-2B11-3E3A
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
#include "dsp_ports/enhancement_adapter.hpp"
#include "dsp_ports/mute_adapter.hpp"
#include "dsp_ports/source_route_adapter.hpp"
#include "dsp_ports/volume_adapter.hpp"
#include "dsp_ports/task_thread.hpp"
#include "enhancement_routes.hpp"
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
// uses-cert: stamp GOLD A8DE-7903-434F-E964
struct Chip {
    /// Ticks once and then keeps ticking in its own thread.
    // uses-cert: stamp GOLD 9B95-828E-9EFC-8CAC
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
    dsp_ports::EnhancementAdapter enhancement{bench.mailbox, bench.snapshot};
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

/// The audio routes of main/ the app calls.
// uses-cert: stamp GOLD FB8C-A3DA-0688-1579
struct AppRoutes {
    /// Builds them over the ports, as main/ does.
    // uses-cert: stamp GOLD EE4C-6773-06E9-3552
    AppRoutes(api::IAudioControl& audio,
              api::IEnhancementControl& enhancement) noexcept
        : profile(audio, gate), enhance(enhancement, gate)
    {
    }

    api::HttpCommandGate gate;
    api::AudioProfileEndpoint profile;
    firmware::EnhanceRoutes enhance;
};

/// The radio as the app reaches it; the NVS of the board outlives it.
// uses-cert: stamp GOLD 4436-7104-45AA-359B
struct AppRadio {
    /// Composes and loads, as at a start.
    // uses-cert: stamp GOLD 698E-4AC9-FAF9-8A1B
    explicit AppRadio(glue_test::Board& board)
        : clock(board.clock),
          side(partsOf(board, chip, mute)),
          ports({board.tuner, chip.audio, side, board.clock}),
          routes(ports.audio, chip.enhancement)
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
    // uses-cert: stamp GOLD 92C9-5E1B-0203-F1D9
    boot::HttpResponse get()
    {
        return routes.profile.handle(
            {boot::HttpMethod::Get, api::kAudioProfilePath, {}});
    }

    /// PUT /api/audio/profile.
    // uses-cert: stamp GOLD 10A0-70EA-A4F0-B2FF
    boot::HttpResponse put(const std::string& body)
    {
        return routes.profile.handle(
            {boot::HttpMethod::Put, api::kAudioProfilePath, body});
    }

    /// POST /api/audio/stereo-enhance.
    // uses-cert: stamp GOLD B131-6F7C-D6E4-8E09
    boot::HttpResponse postStereo(const std::string& body)
    {
        return routes.enhance.stereo.handle(
            {boot::HttpMethod::Post, api::kStereoEnhancePath, body});
    }

    /// POST /api/audio/bass-enhance.
    // uses-cert: stamp GOLD 6D52-46F3-CD17-E4AA
    boot::HttpResponse postBass(const std::string& body)
    {
        return routes.enhance.bass.handle(
            {boot::HttpMethod::Post, api::kBassEnhancePath, body});
    }

    glue_test::FakeUptime& clock;
    Chip chip;
    CountedMute mute{chip.ports.mute};
    firmware::ServicesSide side;
    firmware::ListenerPorts ports;
    AppRoutes routes;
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
