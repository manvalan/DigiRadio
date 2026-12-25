// uses-cert: stamp-file GOLD 2E71-BF24-A703-3F65
/// @file
/// The bodies of /api/audio/output/<id>: the contract with the app.
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <string_view>
#include <utility>

#include "api/api_error.hpp"
#include "api/sound_refusals.hpp"
#include "dsp/imported_biquad.hpp"
#include "dsp/mixer_types.hpp"

namespace api_test {

/// GET of the optical output as the factory leaves it.
constexpr std::string_view kFactoryOpticalBody =
    R"({"id":"toslink","power":"off","stages":4,"correction":[)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0}],"delay_ms":0})";

/// GET of the speaker: eight stages and no delay.
constexpr std::string_view kFactorySpeakerBody =
    R"({"id":"bt_speaker","power":"on","stages":8,"correction":[)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0}]})";

constexpr dsp::ImportedBiquad kGivenStage{0.5, -0.25, 0.125, -1.5, 0.5625};
constexpr std::chrono::milliseconds kGivenDelay{20};

/// GET of the optical output on, with one stage and a delay.
constexpr std::string_view kBusyOpticalBody =
    R"({"id":"toslink","power":"on","stages":4,"correction":[)"
    R"({"b0":0.5,"b1":-0.25,"b2":0.125,"a1":-1.5,"a2":0.5625},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0},)"
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0}],"delay_ms":20})";

/// A PUT with every member.
constexpr std::string_view kEveryOutputPut =
    R"({"power":"on","correction":[)"
    R"({"b0":0.5,"b1":-0.25,"b2":0.125,"a1":-1.5,"a2":0.5625}],)"
    R"("delay_ms":20})";

constexpr std::string_view kFlatPut = R"({"correction":[]})";
constexpr std::string_view kSpeakerOnPut = R"({"power":"on"})";
constexpr std::string_view kShortDelayPut = R"({"delay_ms":0})";
constexpr std::string_view kLongDelayPut = R"({"delay_ms":150})";

/// A stage that passes through, to build long lists.
constexpr std::string_view kPassStage =
    R"({"b0":1,"b1":0,"b2":0,"a1":0,"a2":0})";
constexpr std::string_view kListStart = R"({"correction":[)";
constexpr std::string_view kListEnd = "]}";

// uses-cert: stamp GOLD F101-41A7-530E-E362
struct RefusedOutputBody {
    dsp::MixerOutput output;
    std::string_view body;
    api::SoundRefusal refusal;
};

constexpr std::array<RefusedOutputBody, 7> kRefusedOutputs{{
    {dsp::MixerOutput::BtSpeaker, R"({"power":"off"})",
     api::SoundRefusal::AlwaysOn},
    {dsp::MixerOutput::Esp32, R"({"power":"off"})",
     api::SoundRefusal::AlwaysOn},
    {dsp::MixerOutput::Toslink,
     R"({"correction":[{"b0":1,"b1":0,"b2":0,"a1":0,"a2":1}]})",
     api::SoundRefusal::UnstableFilter},
    {dsp::MixerOutput::Toslink,
     R"({"correction":[{"b0":1000,"b1":0,"b2":0,"a1":0,"a2":0}]})",
     api::SoundRefusal::OutOfRange},
    {dsp::MixerOutput::Toslink, R"({"delay_ms":151})",
     api::SoundRefusal::OutOfRange},
    {dsp::MixerOutput::Toslink, R"({"delay_ms":-1})",
     api::SoundRefusal::OutOfRange},
    {dsp::MixerOutput::Toslink,
     R"({"power":"on","correction":[{"b0":1,"b1":0,"b2":0,)"
     R"("a1":-2,"a2":1}]})",
     api::SoundRefusal::UnstableFilter},
}};

// uses-cert: stamp GOLD B367-995F-0D9A-B09D
struct MalformedOutputBody {
    dsp::MixerOutput output;
    std::string_view body;
    api::ApiError error;
};

constexpr std::array<MalformedOutputBody, 7> kMalformedOutputs{{
    {dsp::MixerOutput::Toslink, "{", api::ApiError::InvalidJson},
    {dsp::MixerOutput::Toslink, "{}", api::ApiError::MissingField},
    {dsp::MixerOutput::Toslink, R"({"power":"standby"})",
     api::ApiError::OutOfRange},
    {dsp::MixerOutput::Toslink, R"({"correction":{}})",
     api::ApiError::WrongType},
    {dsp::MixerOutput::Toslink,
     R"({"correction":[{"b0":1,"b1":0,"b2":0,"a1":0}]})",
     api::ApiError::MissingField},
    {dsp::MixerOutput::Toslink, R"({"delay_ms":1.5})",
     api::ApiError::WrongType},
    {dsp::MixerOutput::Esp32, R"({"delay_ms":10})",
     api::ApiError::OutOfRange},
}};

}  // namespace api_test
