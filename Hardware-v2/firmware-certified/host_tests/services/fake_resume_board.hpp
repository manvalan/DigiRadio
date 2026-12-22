// uses-cert: stamp-file GOLD 9FB6-1146-79F1-05B3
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
// uses-cert: stamp GOLD CBA1-B1D8-B31A-E223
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
// uses-cert: stamp GOLD 9D7D-D224-44C1-6CBE
class FakeResumeBoard final : public svc::IVolume,
                              public svc::ISourceResume,
                              public svc::ITuneTarget,
                              public svc::IAnalogCycle {
public:
    /// The script and the log, open to the test.
    // uses-cert: stamp GOLD 81A6-F7B3-AC2D-DE0C
    [[nodiscard]] BoardScript& script() const noexcept { return script_; }

    /// Logs the volume.
    // uses-cert: stamp GOLD 1C2E-9F7B-9D0F-27A1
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
    // uses-cert: stamp GOLD C1CC-B3A5-7B27-E4C3
    std::expected<void, svc::SourceResumeError> sync() override
    {
        script_.log.emplace_back("sync");
        if (script_.syncFailure) {
            return std::unexpected(*script_.syncFailure);
        }
        return {};
    }

    /// Logs the source; the scripted failure hits the first selection only.
    // uses-cert: stamp GOLD 8B55-AFF1-C7F5-00FE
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
    // uses-cert: stamp GOLD DB9F-288B-8C3D-45A6
    [[nodiscard]] svc::AudioSource lastRadio() const override
    {
        return svc::AudioSource::Dab;
    }

    /// Logs the FM frequency.
    // uses-cert: stamp GOLD 7145-F139-93E0-7A7F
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

    /// As scripted.
    // uses-cert: stamp GOLD A380-1FDB-8EB7-6956
    [[nodiscard]] bool analogOn() const override { return script_.analogOn; }

    /// As scripted.
    // uses-cert: stamp GOLD 9533-5C2C-FAED-E4E8
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return script_.epoch;
    }

private:
    mutable BoardScript script_;
};

}  // namespace svc_test
