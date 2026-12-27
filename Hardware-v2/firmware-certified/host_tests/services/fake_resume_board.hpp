// uses-cert: stamp-file GOLD 2C37-4D8A-9A4A-3ACB
/// @file
/// The board the restore drives: it logs every call and fails on request.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "svc/analog_cycle.hpp"
#include "svc/source_resume.hpp"
#include "svc/tune_target_port.hpp"
#include "svc/volume_port.hpp"

namespace svc_test {

/// The state of the fake board, set and read by the test.
// uses-cert: stamp GOLD 68B6-A208-5778-B8AF
struct BoardScript {
    bool analogOn{true};
    core::PowerEpoch epoch{core::PowerEpoch::first().next()};
    std::optional<svc::VolumeError> volumeFailure;
    std::optional<svc::SourceResumeError> syncFailure;
    std::optional<svc::SourceResumeError> chosenFailure;
    std::optional<svc::TuneError> tuneFailure;
    std::vector<std::string> log;
};

/// Volume, source, tuner and analog supply in one.
// uses-cert: stamp GOLD E203-A360-FD76-6BEC
class FakeResumeBoard final : public svc::IVolume,
                              public svc::ISourceResume,
                              public svc::ITuneTarget,
                              public svc::IAnalogCycle {
public:
    /// The script and the log, open to the test.
    // uses-cert: stamp GOLD 505D-C0E2-FF8F-38C3
    [[nodiscard]] BoardScript& script() const noexcept { return script_; }

    /// Logs the volume.
    // uses-cert: stamp GOLD A4BE-7F93-8EC2-B27E
    std::expected<void, svc::VolumeError> setVolume(
        core::VolumeLevel volume) override
    {
        const auto db = core::truncateTo<core::dB>(volume.value());
        script_.log.push_back("volume " + std::to_string(db.value()));
        if (script_.volumeFailure) {
            return std::unexpected(*script_.volumeFailure);
        }
        return {};
    }

    /// Logs the call.
    // uses-cert: stamp GOLD 83EB-7190-2D54-9FD0
    std::expected<void, svc::SourceResumeError> sync() override
    {
        script_.log.emplace_back("sync");
        if (script_.syncFailure) {
            return std::unexpected(*script_.syncFailure);
        }
        return {};
    }

    /// Logs the source; the scripted failure hits the first selection only.
    // uses-cert: stamp GOLD 485D-022A-CD62-304E
    std::expected<void, svc::SourceResumeError> select(
        svc::AudioSource source) override
    {
        script_.log.push_back(
            "select " + std::to_string(static_cast<int>(source)));
        const auto failure = script_.chosenFailure;
        script_.chosenFailure.reset();
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }

    /// DAB.
    // uses-cert: stamp GOLD 742F-6BF5-BBD5-1EAC
    [[nodiscard]] svc::AudioSource lastRadio() const override
    {
        return svc::AudioSource::Dab;
    }

    /// Logs the FM frequency.
    // uses-cert: stamp GOLD 5366-3844-3760-0731
    std::expected<void, svc::TuneError> tune(
        const svc::TuneTarget& target) override
    {
        script_.log.push_back(
            "tune " + std::to_string(
            std::get<core::Frequency<core::kHz>>(target).value()));
        if (script_.tuneFailure) {
            return std::unexpected(*script_.tuneFailure);
        }
        return {};
    }

    /// Logs the FM frequency; fails as tune() does.
    // uses-cert: stamp GOLD 3559-B7E5-28BF-5CC6
    std::expected<void, svc::TuneError> rejoin(
        const svc::TuneTarget& target) override
    {
        script_.log.push_back(
            "rejoin " + std::to_string(
            std::get<core::Frequency<core::kHz>>(target).value()));
        if (script_.tuneFailure) {
            return std::unexpected(*script_.tuneFailure);
        }
        return {};
    }

    /// As scripted.
    // uses-cert: stamp GOLD BDEB-1AE2-1A8C-E6E7
    [[nodiscard]] bool analogOn() const override { return script_.analogOn; }

    /// As scripted.
    // uses-cert: stamp GOLD A78D-CBE5-C09D-4370
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return script_.epoch;
    }

private:
    mutable BoardScript script_;
};

}  // namespace svc_test
