// uses-cert: stamp-file GOLD 57FC-B207-140D-5B4A
/// @file
/// The whole path of PUT /api/audio/profile on the composition of main/:
/// every command it sends, the wait each is granted, and their sum.
///
/// The worst case of a path is the one in which each command spends its
/// whole wait and the path still goes on. A command said never to be
/// answered is answered at once with OutcomeUnknown, what its caller is told
/// when a wait ends on a command the task took; so no wait is spent here.
/// The composed product has no sound profiles (NoSourceProfile): a change
/// of source sends no profile command.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <numeric>
#include <thread>
#include <variant>
#include <vector>

#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/dsp_ports_test_constants.hpp"
#include "main_glue/app_contract_rig.hpp"
#include "main_glue/mailbox_wait_probe.hpp"
#include "main_glue/stopped_radio.hpp"

namespace {

using app_test::StoppedRadio;
using std::chrono::milliseconds;

/// The commands a profile request can send.
enum class Kind { Bands, Volume, Route, Mute, Unmute, Other };

/// One command and the wait it was granted.
// uses-cert: stamp GOLD 79D2-620A-69EC-1BBC
struct Step {
    Kind kind;
    milliseconds wait;
    bool operator==(const Step&) const = default;
};

constexpr Step kBands{Kind::Bands, dsp_ports::kCurveCommandTimeout};
constexpr Step kVolume{Kind::Volume, dsp_ports::kVolumeTimeout};
constexpr Step kRoute{Kind::Route, dsp_ports::kRouteCommandTimeout};
constexpr Step kUnmute{Kind::Unmute, dsp_ports::kSwitchCommandTimeout};
constexpr milliseconds kPatience =
    dsp_ports::kProfileSameSourceConfirmTimeout;

/// The documented sums. Kept source: the second wait of the bands too.
constexpr milliseconds kKeptSource = kBands.wait + kPatience + kVolume.wait;
/// Change of source: bands, volume, route; no second wait.
constexpr milliseconds kChange = kBands.wait + kVolume.wait + kRoute.wait;
constexpr milliseconds kChangeMuted = kChange + kUnmute.wait;
constexpr milliseconds kChangeDue = kChange + kVolume.wait;
constexpr milliseconds kChangeDueMuted = kChangeDue + kUnmute.wait;
/// A route never answered is asked again, for the source in force.
constexpr milliseconds kRouteLost = kChange + kRoute.wait;
constexpr milliseconds kWorst = kChangeDueMuted + kRoute.wait;

constexpr milliseconds kPortReply{api::kPortReplyTimeoutMs};

/// The kind of a command of the output: mute, unmute or another.
// uses-cert: stamp GOLD 161B-7502-CD15-744A
Kind outputKindOf(const dsp::AudioCommand& command)
{
    if (std::holds_alternative<dsp::Mute>(command)) {
        return Kind::Mute;
    }
    return std::holds_alternative<dsp::Unmute>(command) ? Kind::Unmute
                                                        : Kind::Other;
}

/// The kind of a command.
// uses-cert: stamp GOLD 13A6-FF54-8CEF-C2A0
Kind sentKindOf(const dsp::AudioCommand& command)
{
    if (std::holds_alternative<dsp::ChangeFeature>(command)) {
        return Kind::Bands;
    }
    if (std::holds_alternative<dsp::SetVolumeDb>(command)) {
        return Kind::Volume;
    }
    return std::holds_alternative<dsp::SetSourceIndex>(command)
               ? Kind::Route
               : outputKindOf(command);
}

/// The sum of the waits of those steps.
// uses-cert: stamp GOLD 3139-CEEA-1BDF-0FB9
milliseconds total(const std::vector<Step>& steps)
{
    return std::accumulate(
        steps.begin(), steps.end(), milliseconds::zero(),
        [](milliseconds sum, const Step& step) { return sum + step.wait; });
}

/// The DSP task of a request: it never answers the commands of some kinds,
/// answers the others, and writes down what it took.
// uses-cert: stamp GOLD FFFD-C30D-A174-FE60
class PlannedDsp {
public:
    /// onBands runs as the bands are taken.
    // uses-cert: stamp GOLD FF2F-544E-A383-4E6D
    PlannedDsp(dsp::AudioMailbox& mailbox, std::vector<Kind> unanswered,
               std::function<void()> onBands)
        : mailbox_(mailbox), unanswered_(std::move(unanswered)),
          onBands_(std::move(onBands)),
          thread_([this](const std::stop_token& stop) { serve(stop); })
    {
    }

    /// Stops the task and gives the kinds taken, in order.
    // uses-cert: stamp GOLD 2124-3A2E-5F2E-EF0F
    std::vector<Kind> taken()
    {
        thread_.request_stop();
        thread_.join();
        return taken_;
    }

private:
    // uses-cert: stamp GOLD DDCF-6E59-07C6-7287
    void serve(const std::stop_token& stop)
    {
        while (!stop.stop_requested()) {
            if (const auto next = mailbox_.takeNext()) {
                answer(*next);
            }
            std::this_thread::yield();
        }
    }

    // uses-cert: stamp GOLD BF2A-2B3C-4529-59C7
    void answer(const dsp::AudioMailbox::Pending& next)
    {
        const Kind kind = sentKindOf(next.command);
        taken_.push_back(kind);
        if (kind == Kind::Bands) {
            onBands_();
        }
        const bool lost = std::ranges::contains(unanswered_, kind);
        mailbox_.complete(next.ticket,
            lost ? std::expected<void, dsp::DspError>(
                       std::unexpected(dsp::DspError::OutcomeUnknown))
                 : std::expected<void, dsp::DspError>());
    }

    dsp::AudioMailbox& mailbox_;
    std::vector<Kind> unanswered_;
    std::function<void()> onBands_;
    std::vector<Kind> taken_;
    std::jthread thread_;
};

/// What a request did.
// uses-cert: stamp GOLD 3221-7E43-1A6C-96FD
struct Trace {
    bool succeeded;
    std::vector<Step> steps;
};

/// Each kind taken with the wait its command was granted.
// uses-cert: stamp GOLD AAE6-5237-8A78-99C6
std::vector<Step> stepsOf(const std::vector<Kind>& kinds,
                          const app_test::Waits& waits)
{
    EXPECT_EQ(kinds.size(), waits.size());
    std::vector<Step> steps;
    for (std::size_t at = 0; at < std::min(kinds.size(), waits.size());
         ++at) {
        steps.push_back({kinds[at], waits[at]});
    }
    return steps;
}

/// The PUT, with the bands in force from the moment they are taken.
// uses-cert: stamp GOLD 9ED3-7B6B-81C4-E8D1
Trace put(StoppedRadio& stopped, const api::AudioProfileView& profile,
          const std::vector<Kind>& unanswered)
{
    PlannedDsp task{stopped.radio.chip.bench.mailbox, unanswered,
        [&stopped, &profile] { stopped.comeIntoForce(profile); }};
    app_test::Waits waits;
    const app_test::MailboxWaitProbe probe{waits};
    const bool succeeded =
        stopped.radio.ports.audio.apply(profile).has_value();
    return {succeeded, stepsOf(task.taken(), waits)};
}

/// An output left muted: a standby whose mute and unmute both fail.
// uses-cert: stamp GOLD A8AA-1608-2256-9373
void leaveMuted(StoppedRadio& stopped)
{
    PlannedDsp task{stopped.radio.chip.bench.mailbox,
                    {Kind::Mute, Kind::Unmute}, [] {}};
    EXPECT_FALSE(stopped.radio.side.listening.selector.enter());
}

/// A supply switched off and on that the selector has not yet seen.
// uses-cert: stamp GOLD 917D-1ED5-C4D5-8867
void cyclePower(StoppedRadio& stopped)
{
    auto& supply = stopped.radio.chip.supply;
    supply.epoch = supply.epoch.next();
}

/// Bands taken and never answered but found in force, volume never
/// answered: the longest path of a request that keeps the source.
// uses-cert: stamp GOLD B080-3FD2-EDD8-AFD2
void expectKeptSourcePath(StoppedRadio& stopped,
                          const api::AudioProfileView& profile)
{
    const Trace trace =
        put(stopped, profile, {Kind::Bands, Kind::Volume});
    EXPECT_FALSE(trace.succeeded);
    // The volume is sent: the late bands were confirmed.
    EXPECT_EQ(trace.steps, (std::vector<Step>{kBands, kVolume}));
    EXPECT_EQ(total(trace.steps) + kPatience, kKeptSource);
    EXPECT_LE(kKeptSource, dsp_ports::kProfileApplyBound);
}

/// A change of source asked, with another volume.
// uses-cert: stamp GOLD 4C90-0BE7-2A2E-D8F0
api::AudioProfileView changing(StoppedRadio& stopped)
{
    auto profile = stopped.asking(api::AudioSource::Esp32);
    profile.master = {dsp_ports::test::kOtherDb, dsp_ports::test::kOtherDb};
    return profile;
}

}  // namespace

/// (a) Bands only: the volume shown is sent again all the same.
// uses-cert: stamp GOLD 087A-AD03-876E-90EC
TEST(AppProfilePath, BandsOnlyWaitsWithinTheBound)
{
    StoppedRadio stopped;
    expectKeptSourcePath(stopped, stopped.asking(api::AudioSource::Radio));
}

/// (b) Bands and volume: the same commands and the same sum.
// uses-cert: stamp GOLD A3B0-E758-790E-2D76
TEST(AppProfilePath, BandsAndVolumeWaitWithinTheBound)
{
    StoppedRadio stopped;
    auto profile = stopped.asking(api::AudioSource::Radio);
    profile.master = {dsp_ports::test::kOtherDb, dsp_ports::test::kOtherDb};
    expectKeptSourcePath(stopped, profile);
}

/// The second wait of a kept source is spent in full, in real time, on bands
/// that never come into force.
// uses-cert: stamp GOLD 4D14-5850-5E9B-06A7
TEST(AppProfilePath, AKeptSourceSpendsItsSecondWait)
{
    StoppedRadio stopped;
    const auto profile = stopped.asking(api::AudioSource::Radio);
    PlannedDsp task{stopped.radio.chip.bench.mailbox, {Kind::Bands}, [] {}};
    const auto from = std::chrono::steady_clock::now();
    EXPECT_FALSE(stopped.radio.ports.audio.apply(profile));
    const auto spent = std::chrono::steady_clock::now() - from;
    EXPECT_EQ(task.taken(), std::vector<Kind>{Kind::Bands});
    EXPECT_GE(spent, kPatience);
    EXPECT_LT(spent, kPatience + dsp_ports::test::kWakeSlack);
}

/// (c) A change of source has no second wait: bands in force but late fail
/// the request, and nothing follows.
// uses-cert: stamp GOLD 2F9A-9481-7309-D284
TEST(AppProfilePath, AChangeOfSourceHasNoSecondWait)
{
    StoppedRadio stopped;
    const Trace trace = put(stopped, changing(stopped), {Kind::Bands});
    EXPECT_FALSE(trace.succeeded);
    EXPECT_EQ(trace.steps, std::vector<Step>{kBands});
}

/// (c) Bands, volume, route: 1930 ms.
// uses-cert: stamp GOLD 98DF-91E9-39F8-14B9
TEST(AppProfilePath, AChangeOfSourceWaitsWithinTheBound)
{
    StoppedRadio stopped;
    const Trace trace = put(stopped, changing(stopped), {});
    EXPECT_TRUE(trace.succeeded);
    EXPECT_EQ(trace.steps, (std::vector<Step>{kBands, kVolume, kRoute}));
    EXPECT_EQ(total(trace.steps), kChange);
    EXPECT_LE(kChange, dsp_ports::kProfileApplyBound);
}

/// (c) With the output left muted it is unmuted last: 2180 ms, past the
/// reply time of the port.
// uses-cert: stamp GOLD 48DE-99A6-7472-87C5
TEST(AppProfilePath, AChangeOfSourceFromAMutedOutputPassesTheReplyTime)
{
    StoppedRadio stopped;
    const auto profile = changing(stopped);
    leaveMuted(stopped);
    const Trace trace = put(stopped, profile, {});
    EXPECT_TRUE(trace.succeeded);
    EXPECT_EQ(trace.steps,
              (std::vector<Step>{kBands, kVolume, kRoute, kUnmute}));
    EXPECT_EQ(total(trace.steps), kChangeMuted);
    EXPECT_GT(kChangeMuted, kPortReply);
}

/// (c) With the start-up volume due it is set before the route: 2730 ms.
// uses-cert: stamp GOLD 28C7-55A9-AC40-B6FC
TEST(AppProfilePath, AChangeOfSourceWithTheVolumeDuePassesTheReplyTime)
{
    StoppedRadio stopped;
    const auto profile = changing(stopped);
    cyclePower(stopped);
    const Trace trace = put(stopped, profile, {});
    EXPECT_TRUE(trace.succeeded);
    EXPECT_EQ(trace.steps,
              (std::vector<Step>{kBands, kVolume, kVolume, kRoute}));
    EXPECT_EQ(total(trace.steps), kChangeDue);
    EXPECT_GT(kChangeDue, kPortReply);
}

/// (c) Both together: 2980 ms.
// uses-cert: stamp GOLD C433-CC80-8EBA-71C9
TEST(AppProfilePath, AChangeOfSourceMutedWithTheVolumeDue)
{
    StoppedRadio stopped;
    const auto profile = changing(stopped);
    leaveMuted(stopped);
    cyclePower(stopped);
    const Trace trace = put(stopped, profile, {});
    EXPECT_TRUE(trace.succeeded);
    EXPECT_EQ(trace.steps, (std::vector<Step>{kBands, kVolume, kVolume,
                                              kRoute, kUnmute}));
    EXPECT_EQ(total(trace.steps), kChangeDueMuted);
    EXPECT_GT(kChangeDueMuted, kPortReply);
}

/// (c) A route never answered is asked again, back: 2360 ms.
// uses-cert: stamp GOLD BAC7-7507-40F9-0DE1
TEST(AppProfilePath, ALostRouteIsAskedTwice)
{
    StoppedRadio stopped;
    const Trace trace = put(stopped, changing(stopped), {Kind::Route});
    EXPECT_FALSE(trace.succeeded);
    EXPECT_EQ(trace.steps,
              (std::vector<Step>{kBands, kVolume, kRoute, kRoute}));
    EXPECT_EQ(total(trace.steps), kRouteLost);
    EXPECT_GT(kRouteLost, kPortReply);
}

/// (c) The longest path: volume due, route and way back never answered,
/// output left muted: 3410 ms.
// uses-cert: stamp GOLD D8C8-60D0-A98E-C592
TEST(AppProfilePath, TheLongestPathOfAProfile)
{
    StoppedRadio stopped;
    const auto profile = changing(stopped);
    leaveMuted(stopped);
    cyclePower(stopped);
    const Trace trace =
        put(stopped, profile, {Kind::Route, Kind::Unmute});
    EXPECT_FALSE(trace.succeeded);
    EXPECT_EQ(trace.steps,
              (std::vector<Step>{kBands, kVolume, kVolume, kRoute, kRoute,
                                 kUnmute}));
    EXPECT_EQ(total(trace.steps), kWorst);
}
