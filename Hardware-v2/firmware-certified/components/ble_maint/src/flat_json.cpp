// uses-cert: stamp-file GOLD 8E3F-8B21-83BD-3AA8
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
// uses-cert: stamp GOLD F149-6395-996A-4BDB
class Reader {
public:
    /// Reads from the start of the text.
    // uses-cert: stamp GOLD 5A0A-EE8C-EF1C-85CE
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

// uses-cert: stamp GOLD 2705-179F-24F2-BAEF
void Reader::skipSpaces()
{
    while (pos_ < text_.size() &&
           (text_[pos_] == ' ' || text_[pos_] == '\t' ||
            text_[pos_] == '\n' || text_[pos_] == '\r')) {
        ++pos_;
    }
}

// uses-cert: stamp GOLD 96B7-4C88-C197-009F
bool Reader::tryConsume(char expected)
{
    skipSpaces();
    if (pos_ < text_.size() && text_[pos_] == expected) {
        ++pos_;
        return true;
    }
    return false;
}

// uses-cert: stamp GOLD 060E-9F31-8EC8-73A9
bool Reader::atEnd()
{
    skipSpaces();
    return pos_ == text_.size();
}

// uses-cert: stamp GOLD 8E0B-826D-A15E-AA2C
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

// uses-cert: stamp GOLD 4AF7-C534-3E0B-F0AB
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

// uses-cert: stamp GOLD 7A91-C73D-1E6D-8729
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

// uses-cert: stamp GOLD 2F23-2841-3B92-47ED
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

// uses-cert: stamp GOLD AE61-F8FA-919A-4E78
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
// uses-cert: stamp GOLD 33C4-AA5C-B197-F997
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

// uses-cert: stamp GOLD 8C9E-C8DD-679C-31A5
std::expected<std::vector<JsonField>, JsonError> parseFlatObject(
    std::string_view text)
{
    auto fields = Reader(text).readObject();
    if (fields && hasDuplicateKey(*fields)) {
        return std::unexpected(JsonError::Malformed);
    }
    return fields;
}

// uses-cert: stamp GOLD FD13-8C52-11FA-1629
const std::string* findValue(const std::vector<JsonField>& fields,
                             std::string_view key)
{
    const auto found = std::find_if(
        fields.begin(), fields.end(),
        [key](const JsonField& field) { return field.key == key; });
    return found == fields.end() ? nullptr : &found->value;
}

}  // namespace ble_maint
