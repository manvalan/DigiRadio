// uses-cert: stamp-file GOLD 2ED9-E6A2-DF39-B825
/// @file
/// The values of a JSON body, seen as views on its text.
#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace api {

/// What a JSON value is.
enum class JsonKind { Text, Number, True, False, Null, Object, Array };

/// One value of a body. It views the text of the body, so it lives no
/// longer than that text.
// uses-cert: stamp GOLD E27B-E94D-82F7-F02A
class JsonValue {
public:
    /// Value of a kind; for a text the view excludes the quotes.
    // uses-cert: stamp GOLD 8D6F-4715-44AC-0DCC
    JsonValue(JsonKind kind, std::string_view raw) : kind_(kind), raw_(raw)
    {
    }

    /// What the value is.
    // uses-cert: stamp GOLD B209-6EE7-D92C-1737
    [[nodiscard]] JsonKind kind() const { return kind_; }

    /// The text of the value inside the body.
    // uses-cert: stamp GOLD CE01-A973-10E5-0AC2
    [[nodiscard]] std::string_view raw() const { return raw_; }

private:
    JsonKind kind_;
    std::string_view raw_;
};

/// One member of an object.
// uses-cert: stamp GOLD 1CF3-660B-DE53-25FD
struct JsonMember {
    /// Name of the member, with its escapes decoded.
    std::string name;
    /// Value of the member.
    JsonValue value;
};

/// An object of a body: its members, whose names are all different.
// uses-cert: stamp GOLD 1254-E7B4-7C9C-924D
class JsonObject {
public:
    /// Object with the members that were read.
    // uses-cert: stamp GOLD BDD9-CB12-0CC7-0337
    explicit JsonObject(std::vector<JsonMember> members)
        : members_(std::move(members))
    {
    }

private:
    std::vector<JsonMember> members_;
};

}  // namespace api
