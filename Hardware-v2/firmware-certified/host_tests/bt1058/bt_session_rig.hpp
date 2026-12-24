// uses-cert: stamp-file GOLD A3FC-3566-3218-E547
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
// uses-cert: stamp GOLD 6502-86D6-0015-A4AC
class SessionFixture : public ::testing::Test {
protected:
    bt1058::BtModuleSession session_;
    std::vector<std::string> written_;
    std::uint32_t nowMs_ = kStartMs;

    // uses-cert: stamp GOLD 17D8-848C-9C8E-99B5
    void say(std::string_view line)
    {
        session_.onEvent(bt1058::parseBtLine(line), at(nowMs_));
    }

    // uses-cert: stamp GOLD C8AC-9D5C-F5A5-E430
    void tickAt(std::uint32_t nowMs, BtPhase phase = BtPhase::Ready)
    {
        nowMs_ = nowMs;
        session_.tick(at(nowMs_), {phase, bt1058::DspClock::Running});
    }

    /// Writes the pending line, if any, and returns it.
    // uses-cert: stamp GOLD 9926-96EE-71C3-8C03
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
    // uses-cert: stamp GOLD 59D1-6E78-A190-8B7A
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
    // uses-cert: stamp GOLD 2EB9-FA6C-8E7F-A458
    void identify()
    {
        ModuleModel model;
        ASSERT_EQ(write(), kVersionGet);
        answer(model, kVersionGet);
    }

    // uses-cert: stamp GOLD FBC2-6A4A-590C-5BD5
    void answer(ModuleModel& model, std::string_view line)
    {
        bt1058_test::Replies replies;
        model.take(line, replies);
        for (const std::string& reply : replies) {
            say(reply);
        }
    }

    // uses-cert: stamp GOLD 01C5-F344-F564-9A89
    auto count(std::string_view line) const
    {
        return std::ranges::count(written_, line);
    }

    // uses-cert: stamp GOLD 991A-F121-8077-1238
    BtStatus status() const { return session_.status(BtPhase::Ready); }

    /// Brings right settings to Done, all at the start time.
    // uses-cert: stamp GOLD DF78-CE98-D868-B183
    void settle()
    {
        ModuleModel model;
        tickAt(kStartMs);
        for (std::string line = write(); !line.empty(); line = write()) {
            answer(model, line);
        }
    }

    /// Settles and writes the first query of the A2DP state.
    // uses-cert: stamp GOLD 6B01-281C-F65C-E6BE
    void reachPoll()
    {
        settle();
        tickAt(kStartMs + bt1058::kBtA2dpPollPeriodMs);
        ASSERT_EQ(write(), kPoll);
    }

    /// Writes the lines of a model with wrong settings up to the reboot.
    // uses-cert: stamp GOLD 7778-5DA7-EF5E-605C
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
