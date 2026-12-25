// uses-cert: stamp-file GOLD BD9F-CA28-1B46-C7AE
/// @file
/// The short bodies that only say how a request went.

#include "api/status_answers.hpp"

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"

namespace api {

// uses-cert: stamp GOLD A21B-D9EB-E596-3D3B
std::string statusAnswer(std::string_view token)
{
    JsonBuilder body;
    body.addText(keys::kStatus, token);
    return body.str();
}

// uses-cert: stamp GOLD 8B56-8173-63A7-726F
std::string errorAnswer(std::string_view reason)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kError);
    body.addText(keys::kReason, reason);
    return body.str();
}

// uses-cert: stamp GOLD 2F75-6365-F6CA-7FB7
std::string soundHeldAnswer(std::string_view reason)
{
    JsonBuilder body;
    body.addText(keys::kError, tokens::kSoundHeld);
    body.addText(keys::kReason, reason);
    return body.str();
}

// uses-cert: stamp GOLD 22EB-D66C-0C62-7B64
std::string legacyErrorAnswer(std::string_view token)
{
    JsonBuilder body;
    body.addText(keys::kError, token);
    return body.str();
}

}  // namespace api
