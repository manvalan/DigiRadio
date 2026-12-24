// uses-cert: stamp-file GOLD 1262-C35A-E5A0-7EBC
/// @file
/// Members that are written only when there is something to say.
#pragma once

#include <cstdint>
#include <optional>
#include <string_view>

#include "api/json_builder.hpp"

namespace api {

/// Adds the number when it is known.
template <typename Number>
// uses-cert: stamp GOLD 6A32-A182-51DD-F2D1
void addKnown(JsonBuilder &object, std::string_view name,
              const std::optional<Number> &number)
{
    if (number) {
        object.addSigned(name, static_cast<std::int64_t>(*number));
    }
}

/// Adds the text when it is not empty.
// uses-cert: stamp GOLD DE83-754B-DB26-F511
inline void addFilled(JsonBuilder &object, std::string_view name,
                      std::string_view text)
{
    if (!text.empty()) {
        object.addText(name, text);
    }
}

}  // namespace api
