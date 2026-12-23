// uses-cert: stamp-file GOLD D287-66EB-8757-746E
/// @file
/// Fixture of the tests of the conversation with a powered BT1058.
#pragma once

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "bt1058/bt_module_session.hpp"
#include "bt1058/bt_session_constants.hpp"
#include "bt_instants.hpp"
#include "bt_module_model.hpp"
#include "bt_test_constants.hpp"

namespace bt1058_test {

using boot::BtStatus;
using bt1058::BtPhase;

constexpr std::string_view kVersionGet = "AT+VER\r\n";
constexpr std::string_view kModeGet = "AT+MODCFG\r\n";
constexpr std::string_view kPing = "AT\r\n";
constexpr std::string_view kReboot = "AT+REBOOT\r\n";
constexpr std::string_view kPoll = "AT+A2DPSTAT\r\n";
constexpr std::string_view kPairOn = "AT+PAIR=1\r\n";
constexpr std::string_view kPairOff = "AT+PAIR=0\r\n";

/// Fixture: a session ticked by hand, and every line it wrote.
// uses-cert: stamp GOLD 9E5C-7C00-F158-4BD1
class SessionFixture : public ::testing::Test {
protected:
    bt1058::BtModuleSession session_;
    std::vector<std::string> written_;
    std::uint32_t nowMs_ = kStartMs;

    // uses-cert: stamp GOLD 35DB-E0B4-B225-7772
    void say(std::string_view line)
    {
        session_.onEvent(bt1058::parseBtLine(line), at(nowMs_));
    }

    // uses-cert: stamp GOLD C67F-3BF6-FFDC-DAAF
    void tickAt(std::uint32_t nowMs, BtPhase phase = BtPhase::Ready)
    {
        nowMs_ = nowMs;
        session_.tick(at(nowMs_), {phase, bt1058::DspClock::Running});
    }

    /// Writes the pending line, if any, and returns it.
    // uses-cert: stamp GOLD 5116-098A-120E-76B3
    std::string write()
    {
        const auto out = session_.nextLine(at(nowMs_));
        if (!out) {
            return {};
        }
        session_.markWritten(*out, at(nowMs_));
        written_.emplace_back(out->line);
        return written_.back();
    }

    /// Runs the given ticks with a module that answers at once.
    // uses-cert: stamp GOLD CC4C-59E5-9A35-5ADC
    void converse(ModuleModel& model, std::uint32_t steps)
    {
        for (std::uint32_t step = 0; step < steps; ++step) {
            tickAt(nowMs_ + kStepMs);
            const std::string line = write();
            if (!line.empty()) {
                answer(model, line);
            }
        }
    }

    /// Writes the version question and answers it, as every round starts.
    // uses-cert: stamp GOLD D9AA-9EF6-129D-D607
    void identify()
    {
        ModuleModel model;
        ASSERT_EQ(write(), kVersionGet);
        answer(model, kVersionGet);
    }

    // uses-cert: stamp GOLD FAB0-8AA2-6ADF-868F
    void answer(ModuleModel& model, std::string_view line)
    {
        bt1058_test::Replies replies;
        model.take(line, replies);
        for (const std::string& reply : replies) {
            say(reply);
        }
    }

    // uses-cert: stamp GOLD 9BB2-B46A-0C24-AF4E
    auto count(std::string_view line) const
    {
        return std::ranges::count(written_, line);
    }

    // uses-cert: stamp GOLD 3032-2E97-293B-C30D
    BtStatus status() const { return session_.status(BtPhase::Ready); }

    /// Brings right settings to Done, all at the start time.
    // uses-cert: stamp GOLD 339B-8C6A-EDDA-3735
    void settle()
    {
        ModuleModel model;
        tickAt(kStartMs);
        for (std::string line = write(); !line.empty(); line = write()) {
            answer(model, line);
        }
    }

    /// Settles and writes the first query of the A2DP state.
    // uses-cert: stamp GOLD 5F98-E94A-4F24-AFD5
    void reachPoll()
    {
        settle();
        tickAt(kStartMs + bt1058::kBtA2dpPollPeriodMs);
        ASSERT_EQ(write(), kPoll);
    }

    /// Writes the lines of a model with wrong settings up to the reboot.
    // uses-cert: stamp GOLD AE52-122C-42C8-89E5
    void reachRestart(ModuleModel& model)
    {
        tickAt(kStartMs);
        for (std::string line = write(); line != kReboot; line = write()) {
            ASSERT_FALSE(line.empty());
            answer(model, line);
        }
    }
};

}  // namespace bt1058_test
