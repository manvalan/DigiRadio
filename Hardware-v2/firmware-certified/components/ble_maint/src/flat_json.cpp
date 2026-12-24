// uses-cert: stamp-file GOLD 2907-06EC-C82C-51A2
/// @file
/// Flat JSON object reader: one pass over the text, no allocation beyond the
/// strings it returns.

#include "ble_maint/flat_json.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

namespace ble_maint {

namespace {

/// Reads the members of one object, one character at a time.
// uses-cert: stamp GOLD A9D4-B302-E3E6-4B5E
class Reader {
public:
    /// Reads from the start of the text.
    // uses-cert: stamp GOLD 7D9E-823F-5446-9368
    explicit Reader(std::string_view text) noexcept : text_(text), pos_(0) {}

    /// Reads the whole object and requires nothing after it.
    std::expected<std::vector<JsonField>, JsonError> readObject();

private:
    bool tryConsume(char expected);
    bool atEnd();
    std::optional<std::string> readString();
    std::optional<char> readEscape();
    std::optional<JsonField> readField();
    std::optional<std::vector<JsonField>> readFields();
    void skipSpaces();

    std::string_view text_;
    std::size_t pos_;
};

// uses-cert: stamp GOLD 9165-16D8-48B4-AB86
void Reader::skipSpaces()
{
    while (pos_ < text_.size() &&
           (text_[pos_] == ' ' || text_[pos_] == '\t' ||
            text_[pos_] == '\n' || text_[pos_] == '\r')) {
        ++pos_;
    }
}

// uses-cert: stamp GOLD 6409-5939-F674-043D
bool Reader::tryConsume(char expected)
{
    skipSpaces();
    if (pos_ < text_.size() && text_[pos_] == expected) {
        ++pos_;
        return true;
    }
    return false;
}

// uses-cert: stamp GOLD CFDB-4D2B-B345-D4F9
bool Reader::atEnd()
{
    skipSpaces();
    return pos_ == text_.size();
}

// uses-cert: stamp GOLD 1BE9-D2D8-4B52-E493
std::optional<char> Reader::readEscape()
{
    if (pos_ >= text_.size()) {
        return std::nullopt;
    }
    const char escaped = text_[pos_++];
    if (escaped == '"' || escaped == '\\') {
        return escaped;
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 99FC-6B47-4E6A-1AB7
std::optional<std::string> Reader::readString()
{
    if (!tryConsume('"')) {
        return std::nullopt;
    }
    std::string result;
    while (pos_ < text_.size()) {
        const char next = text_[pos_++];
        if (next == '"') {
            return result;
        }
        const auto kept = next == '\\' ? readEscape() : std::optional(next);
        if (!kept) {
            return std::nullopt;
        }
        result.push_back(*kept);
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD EA40-864E-CD3B-4094
std::optional<JsonField> Reader::readField()
{
    auto key = readString();
    if (!key || !tryConsume(':')) {
        return std::nullopt;
    }
    auto value = readString();
    if (!value) {
        return std::nullopt;
    }
    return JsonField{std::move(*key), std::move(*value)};
}

// uses-cert: stamp GOLD 5386-0791-39CE-B919
std::optional<std::vector<JsonField>> Reader::readFields()
{
    std::vector<JsonField> fields;
    do {
        auto field = readField();
        if (!field) {
            return std::nullopt;
        }
        fields.push_back(std::move(*field));
    } while (tryConsume(','));
    return fields;
}

// uses-cert: stamp GOLD D872-B81B-65B9-C50F
std::expected<std::vector<JsonField>, JsonError> Reader::readObject()
{
    if (!tryConsume('{')) {
        return std::unexpected(JsonError::Malformed);
    }
    auto fields = tryConsume('}') ? std::optional<std::vector<JsonField>>(
                                        std::vector<JsonField>{})
                                  : readFields();
    const bool closed = fields && (fields->empty() || tryConsume('}'));
    if (!closed || !atEnd()) {
        return std::unexpected(JsonError::Malformed);
    }
    return std::move(*fields);
}

/// True when two fields of the list share a key.
// uses-cert: stamp GOLD 7582-1782-951B-E643
bool hasDuplicateKey(const std::vector<JsonField>& fields)
{
    return std::any_of(fields.begin(), fields.end(), [&](const JsonField& a) {
        return std::count_if(fields.begin(), fields.end(),
                             [&](const JsonField& b) {
                                 return a.key == b.key;
                             }) > 1;
    });
}

}  // namespace

// uses-cert: stamp GOLD D5CE-D23E-E573-B53C
std::expected<std::vector<JsonField>, JsonError> parseFlatObject(
    std::string_view text)
{
    auto fields = Reader(text).readObject();
    if (fields && hasDuplicateKey(*fields)) {
        return std::unexpected(JsonError::Malformed);
    }
    return fields;
}

// uses-cert: stamp GOLD CD2F-A77B-6860-0EBD
const std::string* findValue(const std::vector<JsonField>& fields,
                             std::string_view key)
{
    const auto found = std::find_if(
        fields.begin(), fields.end(),
        [key](const JsonField& field) { return field.key == key; });
    return found == fields.end() ? nullptr : &found->value;
}

}  // namespace ble_maint
