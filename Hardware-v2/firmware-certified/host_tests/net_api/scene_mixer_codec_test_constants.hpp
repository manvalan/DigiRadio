// uses-cert: stamp-file GOLD 951D-05CE-A0F6-931A
/// @file
/// The bodies of the v6 mixer: the contract with the app.
#pragma once

#include <array>
#include <string_view>
#include <utility>

#include "api/api_error.hpp"
#include "api/level_meters.hpp"
#include "api/sound_refusals.hpp"
#include "core/quantity.hpp"

namespace api_test {

/// GET as the factory leaves it: scene Radio, optical off, no meters.
constexpr std::string_view kFactoryMixerBody =
    R"({"listening":"radio","sum":true,"inputs":[)"
    R"({"id":"radio","level_db":0.0,"muted":false,"level":"variable",)"
    R"("mute":"ramped","min_db":-80,"max_db":12,"meter_db":null,)"
    R"("available":true},)"
    R"({"id":"bluetooth","level_db":-80.0,"muted":false,)"
    R"("level":"variable","mute":"ramped","min_db":-80,"max_db":12,)"
    R"("meter_db":null,"available":true},)"
    R"({"id":"esp32","level_db":-80.0,"muted":false,"level":"variable",)"
    R"("mute":"ramped","min_db":-80,"max_db":12,"meter_db":null,)"
    R"("available":true}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":0.0,"muted":false,)"
    R"("level":"variable","mute":"ramped","routing":"stereo",)"
    R"("power":"on"},{"id":"toslink","level_db":0.0,"muted":false,)"
    R"("level":"variable","mute":"ramped","routing":"stereo",)"
    R"("power":"off"},{"id":"esp32","level_db":0.0,"muted":false,)"
    R"("level":"variable","mute":"ramped","routing":"stereo",)"
    R"("power":"on"}],"headroom_db":0.0,)"
    R"("scene":{"kind":"factory","id":"radio"}})";

/// GET with radio and phone summed, the speaker lowered and muted, the
/// optical on in mono, meters read, strips moved since the scene and the
/// ESP32 input one that may not be opened.
constexpr std::string_view kBusyMixerBody =
    R"({"listening":"bluetooth","sum":true,"inputs":[)"
    R"({"id":"radio","level_db":0.0,"muted":false,"level":"variable",)"
    R"("mute":"ramped","min_db":-80,"max_db":12,)"
    R"("meter_db":[-20.0,-21.0],"available":true},)"
    R"({"id":"bluetooth","level_db":0.0,"muted":false,)"
    R"("level":"variable","mute":"ramped","min_db":-80,"max_db":12,)"
    R"("meter_db":[-30.0,-31.0],"available":true},)"
    R"({"id":"esp32","level_db":-80.0,"muted":false,"level":"variable",)"
    R"("mute":"ramped","min_db":-80,"max_db":12,)"
    R"("meter_db":[-40.0,-41.0],"available":false}],)"
    R"("outputs":[{"id":"bt_speaker","level_db":-30.0,"muted":true,)"
    R"("level":"variable","mute":"ramped","routing":"stereo",)"
    R"("power":"on"},{"id":"toslink","level_db":-3.5,"muted":false,)"
    R"("level":"variable","mute":"ramped","routing":"mono",)"
    R"("power":"on"},{"id":"esp32","level_db":0.0,"muted":false,)"
    R"("level":"variable","mute":"ramped","routing":"stereo",)"
    R"("power":"on"}],"headroom_db":-3.0,"scene":{"kind":"custom"}})";

constexpr std::array<api::StereoLevel, 3> kBusyMeters{{
    {{-20}, {-21}}, {{-30}, {-31}}, {{-40}, {-41}}}};

constexpr core::Level<core::ddB> kSpeakerLowered{-300};
constexpr core::Level<core::ddB> kOpticalLowered{-35};
constexpr core::Level<core::ddB> kSummedRoom{-30};

/// A PUT with every member, on inputs and outputs.
constexpr std::string_view kEveryChangeBody =
    R"({"inputs":[{"id":"bluetooth","level_db":-3.5,"muted":true}],)"
    R"("outputs":[{"id":"toslink","level_db":12,"muted":false,)"
    R"("routing":"swapped","power":"on"}]})";

constexpr core::Level<core::ddB> kAskedInputDeciDb{-35};
constexpr core::Level<core::ddB> kAskedOutputDeciDb{120};
constexpr std::size_t kEveryChangeCount = 6;

/// The two channels, equal, alone and beside the same "level_db".
constexpr std::array<std::string_view, 2> kPairedBodies{
    R"({"inputs":[{"id":"radio","level_l_db":-3.5,"level_r_db":-3.5}]})",
    R"({"inputs":[{"id":"radio","level_db":-3.5,)"
    R"("level_l_db":-3.5,"level_r_db":-3.5}]})"};

using RefusedBody = std::pair<std::string_view, api::SoundRefusal>;

constexpr std::array<RefusedBody, 5> kRefusedMixerBodies{{
    {R"({"inputs":[{"id":"radio","level_l_db":-3,"level_r_db":-4}]})",
     api::SoundRefusal::UnpairedLevels},
    {R"({"inputs":[{"id":"radio","level_l_db":-3}]})",
     api::SoundRefusal::UnpairedLevels},
    {R"({"outputs":[{"id":"esp32","level_r_db":-3}]})",
     api::SoundRefusal::UnpairedLevels},
    {R"({"inputs":[{"id":"radio","level_db":12.1}]})",
     api::SoundRefusal::OutOfRange},
    {R"({"outputs":[{"id":"esp32","level_db":-80.1}]})",
     api::SoundRefusal::OutOfRange},
}};

using MalformedBody = std::pair<std::string_view, api::ApiError>;

constexpr std::array<MalformedBody, 15> kMalformedMixerBodies{{
    {"{", api::ApiError::InvalidJson},
    {"{}", api::ApiError::MissingField},
    {R"({"inputs":[]})", api::ApiError::MissingField},
    {R"({"inputs":{}})", api::ApiError::WrongType},
    {R"({"inputs":[1]})", api::ApiError::WrongType},
    {R"({"inputs":[{"id":"radio"}]})", api::ApiError::MissingField},
    {R"({"inputs":[{"id":"tv","muted":true}]})", api::ApiError::OutOfRange},
    {R"({"inputs":[{"id":"radio","muted":1}]})", api::ApiError::WrongType},
    {R"({"inputs":[{"id":"radio","level_db":"0"}]})",
     api::ApiError::WrongType},
    {R"({"inputs":[{"id":"radio","level_l_db":"0","level_r_db":0}]})",
     api::ApiError::WrongType},
    {R"({"inputs":[{"id":"radio","level_db":0,)"
     R"("level_l_db":-1,"level_r_db":-1}]})",
     api::ApiError::OutOfRange},
    {R"({"outputs":[{"id":"toslink","routing":"surround"}]})",
     api::ApiError::OutOfRange},
    {R"({"outputs":[{"id":"toslink","power":true}]})",
     api::ApiError::WrongType},
    {R"({"inputs":[{"id":"radio","muted":true},)"
     R"({"id":"radio","muted":false}]})",
     api::ApiError::OutOfRange},
    {R"({"outputs":[{"id":"toslink","level_db":-6},)"
     R"({"id":"toslink","level_db":-3}]})",
     api::ApiError::OutOfRange},
}};

}  // namespace api_test
