// uses-cert: stamp-file GOLD F50F-823A-1CC3-380C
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

// uses-cert: stamp GOLD 4AEB-9F63-76C0-8D06
std::string soundHeldAnswer(std::string_view reason)
{
    return soundHeldBody(reason).str();
}

// uses-cert: stamp GOLD 8742-1899-0332-6ABB
JsonBuilder soundHeldBody(std::string_view reason)
{
    JsonBuilder body;
    body.addText(keys::kError, tokens::kSoundHeld);
    body.addText(keys::kReason, reason);
    return body;
}

// uses-cert: stamp GOLD 22EB-D66C-0C62-7B64
std::string legacyErrorAnswer(std::string_view token)
{
    JsonBuilder body;
    body.addText(keys::kError, token);
    return body.str();
}

}  // namespace api
