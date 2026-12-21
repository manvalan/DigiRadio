// uses-cert: stamp-file GOLD 4CB0-331D-9684-C69F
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
// uses-cert: stamp GOLD 3D4B-982C-1FB3-F339
void addKnown(JsonBuilder &object, std::string_view name,
              const std::optional<Number> &number)
{
    if (number) {
        object.addSigned(name, static_cast<std::int64_t>(*number));
    }
}

/// Adds the text when it is not empty.
// uses-cert: stamp GOLD CAFF-D3AF-AB12-9EA3
inline void addFilled(JsonBuilder &object, std::string_view name,
                      std::string_view text)
{
    if (!text.empty()) {
        object.addText(name, text);
    }
}

}  // namespace api
