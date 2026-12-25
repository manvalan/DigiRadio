// uses-cert: stamp-file GOLD 8C26-F69B-5F21-E005
/// @file
/// The bodies of /api/audio/eq: the contract with the app.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>

#include "api/api_error.hpp"
#include "api/sound_refusals.hpp"
#include "core/quantity.hpp"

namespace api_test {

/// The factory list, the same in every GET.
constexpr std::string_view kFactoryPresetList =
    R"("factory":[{"id":"neutral","name":"Neutro"},)"
    R"({"id":"music","name":"Musica"},{"id":"bass","name":"Bassi"},)"
    R"({"id":"classical","name":"Classica"},)"
    R"({"id":"voice","name":"Voce"},{"id":"night","name":"Notte"},)"
    R"({"id":"rock","name":"Rock"},{"id":"pop","name":"Pop"},)"
    R"({"id":"dance","name":"Dance"},{"id":"live","name":"Live"},)"
    R"({"id":"large_hall","name":"Sala grande"},)"
    R"({"id":"jazz","name":"Jazz"}],)";

/// GET as the factory leaves it: preset Neutral, no user preset.
constexpr std::string_view kFactoryEqHead =
    R"({"active":{"kind":"factory","id":"neutral"},"bands":[)"
    R"({"type":"low_shelf","freq_hz":31,"q":1.41,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":63,"q":1.41,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":125,"q":1.41,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":250,"q":1.41,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":500,"q":1.41,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":1000,"q":1.41,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":2000,"q":1.41,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":4000,"q":1.41,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":8000,"q":1.41,"gain_db":0.0},)"
    R"({"type":"high_shelf","freq_hz":16000,"q":1.41,"gain_db":0.0}],)"
    R"("boost_db":0.0,)";

/// The rest of that body, after the factory list.
constexpr std::string_view kFactoryEqTail =
    R"("user":[{"slot":0,"used":false},{"slot":1,"used":false},)"
    R"({"slot":2,"used":false},{"slot":3,"used":false},)"
    R"({"slot":4,"used":false},{"slot":5,"used":false},)"
    R"({"slot":6,"used":false},{"slot":7,"used":false},)"
    R"({"slot":8,"used":false},{"slot":9,"used":false}]})";

/// GET with a curve of its own and two presets of the user: up to the
/// factory list, then after it. The curve has every shape, at the ends of
/// every range.
constexpr std::string_view kOwnEqHead =
    R"({"active":{"kind":"custom"},)"
    R"("bands":[{"type":"high_pass","freq_hz":20,"q":0.1,)"
    R"("gain_db":0.0},)"
    R"({"type":"low_shelf","freq_hz":63,"q":10,"gain_db":-12.0},)"
    R"({"type":"peak","freq_hz":125,"q":0.71,"gain_db":12.0},)"
    R"({"type":"notch","freq_hz":250,"q":2,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":500,"q":1,"gain_db":3.5},)"
    R"({"type":"peak","freq_hz":1000,"q":1,"gain_db":-3.5},)"
    R"({"type":"peak","freq_hz":2000,"q":1,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":4000,"q":1,"gain_db":0.0},)"
    R"({"type":"high_shelf","freq_hz":8000,"q":1,"gain_db":6.0},)"
    R"({"type":"low_pass","freq_hz":20000,"q":0.71,"gain_db":0.0}])"
    R"(,"boost_db":8.2,)";

constexpr std::string_view kOwnEqTail =
    R"("user":[{"slot":0,"used":true,"name":"Cucina"},)"
    R"({"slot":1,"used":false},)"
    R"({"slot":2,"used":false},{"slot":3,"used":false},)"
    R"({"slot":4,"used":false},{"slot":5,"used":false},)"
    R"({"slot":6,"used":false},{"slot":7,"used":false},)"
    R"({"slot":8,"used":false},)"
    R"({"slot":9,"used":true,"name":"Sera \"tardi\""}]})";

/// The PUT of the same curve.
constexpr std::string_view kOwnCurvePut =
    "{"
    R"("bands":[{"type":"high_pass","freq_hz":20,"q":0.1,)"
    R"("gain_db":0.0},)"
    R"({"type":"low_shelf","freq_hz":63,"q":10,"gain_db":-12.0},)"
    R"({"type":"peak","freq_hz":125,"q":0.71,"gain_db":12.0},)"
    R"({"type":"notch","freq_hz":250,"q":2,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":500,"q":1,"gain_db":3.5},)"
    R"({"type":"peak","freq_hz":1000,"q":1,"gain_db":-3.5},)"
    R"({"type":"peak","freq_hz":2000,"q":1,"gain_db":0.0},)"
    R"({"type":"peak","freq_hz":4000,"q":1,"gain_db":0.0},)"
    R"({"type":"high_shelf","freq_hz":8000,"q":1,"gain_db":6.0},)"
    R"({"type":"low_pass","freq_hz":20000,"q":0.71,"gain_db":0.0}])"
    "}";

constexpr std::string_view kFirstName = "Cucina";
constexpr std::string_view kLastName = R"(Sera "tardi")";
constexpr core::Level<core::ddB> kOwnBoost{82};

/// The active member of a user preset.
constexpr std::string_view kUserActive =
    R"("active":{"kind":"user","slot":9})";

constexpr std::uint8_t kLastSlot = 9;

constexpr std::array<std::string_view, 2> kPresetPuts{
    R"({"preset":{"kind":"factory","id":"large_hall"}})",
    R"({"preset":{"kind":"user","slot":9}})"};

/// Saves with the shortest and the longest name.
constexpr std::string_view kShortSave = R"({"slot":9,"name":"a"})";
constexpr std::string_view kLongSave =
    R"({"slot":9,"name":"abcdefghijklmnopqrstuvwx"})";
constexpr std::string_view kShortName = "a";
constexpr std::string_view kLongName = "abcdefghijklmnopqrstuvwx";
constexpr std::string_view kSlotBody = R"({"slot":9})";

using RefusedEqBody = std::pair<std::string_view, api::SoundRefusal>;

constexpr std::array<RefusedEqBody, 4> kRefusedChoices{{
    {R"({"preset":{"kind":"factory","id":"disco"}})",
     api::SoundRefusal::UnknownPreset},
    {R"({"preset":{"kind":"factory","id":"Rock"}})",
     api::SoundRefusal::UnknownPreset},
    {R"({"preset":{"kind":"user","slot":10}})",
     api::SoundRefusal::UnknownPreset},
    {R"({"preset":{"kind":"user","slot":-1}})",
     api::SoundRefusal::UnknownPreset},
}};

/// One band out of range in a list of ten: the word replaced in the good
/// curve and what takes its place.
using Spoiled = std::pair<std::string_view, std::string_view>;

constexpr std::array<Spoiled, 7> kOutOfRangeBands{{
    {R"("freq_hz":20,)", R"("freq_hz":19,)"},
    {R"("freq_hz":20000)", R"("freq_hz":20001)"},
    {R"("freq_hz":20000)", R"("freq_hz":1e300)"},
    {R"("q":0.1,)", R"("q":0.09,)"},
    {R"("q":10,)", R"("q":10.1,)"},
    {R"("gain_db":-12.0)", R"("gain_db":-12.1)"},
    {R"("gain_db":12.0)", R"("gain_db":1e300)"},
}};

constexpr std::array<Spoiled, 4> kMalformedBands{{
    {R"("type":"notch")", R"("type":"shelf")"},
    {R"("type":"notch",)", ""},
    {R"("q":2,)", R"("q":"2",)"},
    {R"(,"gain_db":6.0)", ""},
}};

constexpr std::array<api::ApiError, 4> kMalformedBandErrors{
    api::ApiError::OutOfRange, api::ApiError::MissingField,
    api::ApiError::WrongType, api::ApiError::MissingField};

using MalformedEqBody = std::pair<std::string_view, api::ApiError>;

constexpr std::array<MalformedEqBody, 7> kMalformedChoices{{
    {"{", api::ApiError::InvalidJson},
    {"{}", api::ApiError::MissingField},
    {R"({"bands":[]})", api::ApiError::OutOfRange},
    {R"({"bands":{}})", api::ApiError::WrongType},
    {R"({"preset":"rock"})", api::ApiError::WrongType},
    {R"({"preset":{"kind":"custom"}})", api::ApiError::OutOfRange},
    {R"({"preset":{"kind":"user","slot":1},"bands":[]})",
     api::ApiError::OutOfRange},
}};

constexpr std::array<RefusedEqBody, 5> kRefusedSaves{{
    {R"({"slot":10,"name":"a"})", api::SoundRefusal::UnknownPreset},
    {R"({"kind":"factory","id":"rock","name":"a"})",
     api::SoundRefusal::ReadOnly},
    {R"({"slot":0,"name":""})", api::SoundRefusal::BadName},
    {R"({"slot":0,"name":"abcdefghijklmnopqrstuvwxy"})",
     api::SoundRefusal::BadName},
    {R"({"slot":0,"name":"èèèèèèèèèèèèè"})", api::SoundRefusal::BadName},
}};

constexpr std::array<RefusedEqBody, 2> kRefusedSlots{{
    {R"({"slot":10})", api::SoundRefusal::UnknownPreset},
    {R"({"kind":"factory","id":"rock"})", api::SoundRefusal::ReadOnly},
}};

constexpr std::array<MalformedEqBody, 3> kMalformedSaves{{
    {"{}", api::ApiError::MissingField},
    {R"({"slot":0})", api::ApiError::MissingField},
    {R"({"slot":0,"name":1})", api::ApiError::WrongType},
}};

}  // namespace api_test
