// uses-cert: stamp-file GOLD BC06-8FC5-30B8-1C98
/// @file
/// The bodies of /api/audio/mixer/scenes: the contract with the app.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

#include "api/api_error.hpp"
#include "api/sound_refusals.hpp"

namespace api_test {

/// GET as the factory leaves it.
constexpr std::string_view kFactoryShelfBody =
    R"({"active":{"kind":"factory","id":"radio"},"factory":[)"
    R"({"id":"radio"},{"id":"bluetooth"},{"id":"web_radio"},)"
    R"({"id":"radio_phone"}],"user":[{"slot":1,"used":false},)"
    R"({"slot":2,"used":false},{"slot":3,"used":false},)"
    R"({"slot":4,"used":false},{"slot":5,"used":false},)"
    R"({"slot":6,"used":false},{"slot":7,"used":false},)"
    R"({"slot":8,"used":false}]})";

constexpr std::uint8_t kFirstSlot = 1;
constexpr std::uint8_t kLastSlot = 8;
/// Recall, save and clear.
constexpr int kShelfCommands = 3;

/// GET with the first and last slot used and a user scene playing.
constexpr std::string_view kUsedShelfBody =
    R"({"active":{"kind":"user","slot":8},"factory":[)"
    R"({"id":"radio"},{"id":"bluetooth"},{"id":"web_radio"},)"
    R"({"id":"radio_phone"}],"user":[{"slot":1,"used":true},)"
    R"({"slot":2,"used":false},{"slot":3,"used":false},)"
    R"({"slot":4,"used":false},{"slot":5,"used":false},)"
    R"({"slot":6,"used":false},{"slot":7,"used":false},)"
    R"({"slot":8,"used":true}]})";

/// The active scene when the strips were moved.
constexpr std::string_view kCustomActive = R"("active":{"kind":"custom"})";

/// The POST of each factory scene, in the order of the enum.
constexpr std::array<std::string_view, 4> kFactoryRecalls{
    R"({"kind":"factory","id":"radio"})",
    R"({"kind":"factory","id":"bluetooth"})",
    R"({"kind":"factory","id":"web_radio"})",
    R"({"kind":"factory","id":"radio_phone"})"};

constexpr std::string_view kUserRecall = R"({"kind":"user","slot":8})";
constexpr std::string_view kSlotBody = R"({"slot":1})";

using RefusedShelfBody = std::pair<std::string_view, api::SoundRefusal>;

constexpr std::array<RefusedShelfBody, 4> kRefusedRecalls{{
    {R"({"kind":"factory","id":"disco"})",
     api::SoundRefusal::UnknownScene},
    {R"({"kind":"user","slot":0})", api::SoundRefusal::UnknownScene},
    {R"({"kind":"user","slot":9})", api::SoundRefusal::UnknownScene},
    {R"({"kind":"user","slot":257})", api::SoundRefusal::UnknownScene},
}};

constexpr std::array<RefusedShelfBody, 3> kRefusedSlots{{
    {R"({"kind":"factory","id":"radio"})", api::SoundRefusal::ReadOnly},
    {R"({"slot":0})", api::SoundRefusal::UnknownScene},
    {R"({"slot":9})", api::SoundRefusal::UnknownScene},
}};

using MalformedShelfBody = std::pair<std::string_view, api::ApiError>;

constexpr std::array<MalformedShelfBody, 6> kMalformedRecalls{{
    {"[]", api::ApiError::InvalidJson},
    {"{}", api::ApiError::MissingField},
    {R"({"kind":"custom"})", api::ApiError::OutOfRange},
    {R"({"kind":"factory"})", api::ApiError::MissingField},
    {R"({"kind":"user"})", api::ApiError::MissingField},
    {R"({"kind":"user","slot":"1"})", api::ApiError::WrongType},
}};

constexpr std::array<MalformedShelfBody, 3> kMalformedSlots{{
    {"{", api::ApiError::InvalidJson},
    {"{}", api::ApiError::MissingField},
    {R"({"slot":1.5})", api::ApiError::WrongType},
}};

}  // namespace api_test
