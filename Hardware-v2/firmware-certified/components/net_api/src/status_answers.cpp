// uses-cert: stamp-file GOLD 090E-8DD3-5866-E398
/// @file
/// The short bodies that only say how a request went.

#include "api/status_answers.hpp"

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"

namespace api {

// uses-cert: stamp GOLD D5B4-7B8E-9B28-8E08
std::string statusAnswer(std::string_view token)
{
    JsonBuilder body;
    body.addText(keys::kStatus, token);
    return body.str();
}

// uses-cert: stamp GOLD 44C3-69A9-3A59-D3CD
std::string errorAnswer(std::string_view reason)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kError);
    body.addText(keys::kReason, reason);
    return body.str();
}

// uses-cert: stamp GOLD 4CE7-13D0-2D61-1050
std::string legacyErrorAnswer(std::string_view token)
{
    JsonBuilder body;
    body.addText(keys::kError, token);
    return body.str();
}

}  // namespace api
