// uses-cert: stamp-file GOLD 793B-9B52-C7CE-DEF9
/// @file
/// The DSP parameter bodies of the app contract.
#include "api/dsp_param_codec.hpp"

#include <algorithm>
#include <utility>

#include "api/json_builder.hpp"
#include "api/json_keys.hpp"
#include "api/json_reader.hpp"

namespace api {
namespace {

/// True for a printable ASCII character.
// uses-cert: stamp GOLD 3327-01BE-79C0-EFBD
bool isPlain(char symbol)
{
    return symbol >= kFirstPrintable && symbol <= kLastPrintable;
}

/// The value of the member, which must be in range.
// uses-cert: stamp GOLD 2CB5-C3E2-477E-46B9
std::expected<DspParamValue, ApiError> valueOf(const JsonObject& body)
{
    return body.decimal(keys::kValue).and_then([](double number) {
        return DspParamValue::make(number).transform_error(
            [](core::RangeError) { return ApiError::OutOfRange; });
    });
}

/// The write of an object.
// uses-cert: stamp GOLD F7BD-7819-8C6E-7ED8
std::expected<DspParamWrite, ApiError> writeOf(const JsonObject& body)
{
    auto name = body.text(keys::kName).and_then(
        [](const std::string& text) { return DspParamName::make(text); });
    if (!name) {
        return std::unexpected(name.error());
    }
    return valueOf(body).transform([&name](DspParamValue value) {
        return DspParamWrite{std::move(*name), value};
    });
}

}  // namespace

// uses-cert: stamp GOLD A0F7-1F60-0A30-1C72
std::expected<DspParamName, ApiError> DspParamName::make(
    std::string_view text)
{
    if (text.empty() || text.size() > kMaxDspParamNameBytes ||
        !std::ranges::all_of(text, isPlain)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return DspParamName(std::string(text));
}

// uses-cert: stamp GOLD 40B6-55B4-866E-8C21
std::expected<DspParamWrite, ApiError> parseDspParamWrite(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(writeOf);
}

// uses-cert: stamp GOLD 221A-834C-2739-D864
std::string serializeDspParams(const std::vector<DspParamView>& params)
{
    JsonArrayBuilder list;
    for (const DspParamView& param : params) {
        JsonBuilder item;
        item.addText(keys::kName, param.name.text());
        item.addUnsigned(keys::kAddress, param.address.value());
        list.addObject(item);
    }
    JsonBuilder body;
    body.addArray(keys::kParams, list);
    return body.str();
}

}  // namespace api
