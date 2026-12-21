// uses-cert: stamp-file GOLD 0983-7EA3-DFA9-8724
/// @file
/// Position of the reader inside a JSON text.
#pragma once

#include <algorithm>
#include <cstddef>
#include <string_view>

#include "api/api_constants.hpp"

namespace api {

/// The part of a text that is still to be read.
// uses-cert: stamp GOLD F59D-5F05-5D40-9E57
class JsonCursor {
public:
    /// Cursor at the start of a text.
    // uses-cert: stamp GOLD BCB7-6420-9154-613B
    explicit JsonCursor(std::string_view text) : rest_(text) {}

    /// The text still to be read.
    // uses-cert: stamp GOLD 5EEF-486E-A4BA-02F7
    [[nodiscard]] std::string_view rest() const { return rest_; }

    /// The next character, or the null character at the end.
    // uses-cert: stamp GOLD 1DBD-DA00-A230-526A
    [[nodiscard]] char peek() const
    {
        return rest_.empty() ? '\0' : rest_.front();
    }

    /// The text read since the cursor had the given rest.
    // uses-cert: stamp GOLD AF8E-A9D6-5753-9684
    [[nodiscard]] std::string_view readSince(std::string_view start) const
    {
        return start.substr(0, start.size() - rest_.size());
    }

    /// Moves past characters, stopping at the end.
    // uses-cert: stamp GOLD 0758-C480-ABAD-F1A6
    void advance(std::size_t count = 1)
    {
        rest_.remove_prefix(std::min(count, rest_.size()));
    }

    /// Moves past the spaces before the next token.
    // uses-cert: stamp GOLD 246B-A6C3-E9FE-5BA7
    void skipSpaces() { advance(rest_.find_first_not_of(kSpaces)); }

private:
    std::string_view rest_;
};

}  // namespace api
