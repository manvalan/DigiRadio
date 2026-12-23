// uses-cert: stamp-file GOLD EF1C-F2E2-2BF0-2B3F
/// @file
/// Drives one order as the session does.
#pragma once

#include <cstdint>
#include <string>

#include "bt1058/bt_job_run.hpp"
#include "bt_instants.hpp"

namespace bt1058_test {

/// Writes the pending line of the order, if any, and returns it.
// uses-cert: stamp GOLD 670B-C4A6-B701-0DB5
inline std::string writeLine(bt1058::IBtJobRun& run, std::uint32_t nowMs)
{
    const auto line = run.nextLine(at(nowMs));
    if (!line) {
        return {};
    }
    run.markSent(at(nowMs));
    return std::string(line->text);
}

/// Gives the order one line of the module that is not OK or ERROR.
// uses-cert: stamp GOLD 202A-2986-B6FE-7B40
inline void say(bt1058::IBtJobRun& run, const std::string& line)
{
    run.onEvent(bt1058::parseBtLine(line));
}

/// How the order failed; nothing while it runs or when it did well.
// uses-cert: stamp GOLD 48AF-9EC6-9040-970F
inline std::optional<bt1058::BtJobFailure> failureOf(
    const bt1058::IBtJobRun& run)
{
    const auto report = run.report();
    if (!report || report->has_value()) {
        return std::nullopt;
    }
    return report->error();
}

}  // namespace bt1058_test
