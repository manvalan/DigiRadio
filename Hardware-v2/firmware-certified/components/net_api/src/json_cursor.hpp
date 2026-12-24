// uses-cert: stamp-file GOLD 8411-FADD-E556-99BC
/// @file
/// Position of the reader inside a JSON text.
#pragma once

#include <algorithm>
#include <cstddef>
#include <string_view>

#include "api/api_constants.hpp"

namespace api {

/// The part of a text that is still to be read.
// uses-cert: stamp GOLD 368D-EE56-BD46-5847
class JsonCursor {
public:
    /// Cursor at the start of a text.
    // uses-cert: stamp GOLD 4E19-C7CF-FDEB-B21D
    explicit JsonCursor(std::string_view text) : rest_(text) {}

    /// The text still to be read.
    // uses-cert: stamp GOLD ECE8-55F2-161A-F17E
    [[nodiscard]] std::string_view rest() const { return rest_; }

    /// The next character, or the null character at the end.
    // uses-cert: stamp GOLD 2E14-C136-384E-1CDF
    [[nodiscard]] char peek() const
    {
        return rest_.empty() ? '\0' : rest_.front();
    }

    /// The text read since the cursor had the given rest.
    // uses-cert: stamp GOLD 5AF5-DE93-51F8-777A
    [[nodiscard]] std::string_view readSince(std::string_view start) const
    {
        return start.substr(0, start.size() - rest_.size());
    }

    /// Moves past characters, stopping at the end.
    // uses-cert: stamp GOLD D006-EEDC-34AD-C0E4
    void advance(std::size_t count = 1)
    {
        rest_.remove_prefix(std::min(count, rest_.size()));
    }

    /// Moves past the spaces before the next token.
    // uses-cert: stamp GOLD C209-B0D4-1F9A-FA84
    void skipSpaces() { advance(rest_.find_first_not_of(kSpaces)); }

private:
    std::string_view rest_;
};

}  // namespace api
