// uses-cert: stamp-file GOLD 7F06-B3B7-0040-15E9
/// @file
/// The bodies and the query of /api/dsp/cell.
#include "api/cell_codec.hpp"

#include <charconv>
#include <cstdint>
#include <limits>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {
namespace {

/// The cell with the number, or OutOfRange.
// uses-cert: stamp GOLD 8CDA-CE2F-7B65-5F04
std::expected<dsp::CellAddress, ApiError> cellOf(std::int64_t number)
{
    const auto cell = dsp::parameterCell(number);
    if (!cell) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return *cell;
}

/// The word with the number, or OutOfRange.
// uses-cert: stamp GOLD 81B0-2F26-B0D8-D5F6
std::expected<dsp::ParamWord, ApiError> wordOf(std::int64_t number)
{
    using Limits = std::numeric_limits<std::int32_t>;
    if (number < Limits::min() || number > Limits::max()) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return dsp::ParamWord{static_cast<std::int32_t>(number)};
}

/// The write of an object.
// uses-cert: stamp GOLD 1739-50A9-4936-5E48
std::expected<CellValue, ApiError> writeOf(const JsonObject& body)
{
    const auto cell = body.integer(keys::kAddress).and_then(cellOf);
    if (!cell) {
        return std::unexpected(cell.error());
    }
    return body.integer(keys::kWord).and_then(wordOf).transform(
        [&cell](dsp::ParamWord word) { return CellValue{*cell, word}; });
}

/// Adds the address and the word.
// uses-cert: stamp GOLD 0DA3-D2A5-40FA-A70B
void addCell(JsonBuilder& body, const CellValue& value)
{
    body.addUnsigned(keys::kAddress, dsp::addressOf(value.cell));
    body.addSigned(keys::kWord, value.word.value());
}

}  // namespace

// uses-cert: stamp GOLD 7BE3-5FB8-0E38-5EF6
std::expected<CellValue, ApiError> parseCellWrite(std::string_view body)
{
    return JsonReader::parse(body).and_then(writeOf);
}

// uses-cert: stamp GOLD 5382-FEB7-482C-291A
std::expected<dsp::CellAddress, ApiError> parseCellQuery(
    std::string_view query)
{
    const std::string_view name = keys::kAddress;
    if (!query.starts_with(name) || !query.substr(name.size())
                                         .starts_with('=')) {
        return std::unexpected(ApiError::MissingField);
    }
    const std::string_view digits = query.substr(name.size() + 1);
    std::int64_t number = 0;
    const char* const end = digits.data() + digits.size();
    const auto read = std::from_chars(digits.data(), end, number);
    if (read.ec != std::errc{} || read.ptr != end) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return cellOf(number);
}

// uses-cert: stamp GOLD 4969-FADB-4C94-C256
std::string serializeCell(const CellValue& value)
{
    JsonBuilder body;
    addCell(body, value);
    return body.str();
}

// uses-cert: stamp GOLD 5F43-7C9C-D951-1C3D
std::string serializeWrittenCell(const CellValue& value)
{
    JsonBuilder body;
    body.addText(keys::kStatus, tokens::kOk);
    addCell(body, value);
    return body.str();
}

}  // namespace api
