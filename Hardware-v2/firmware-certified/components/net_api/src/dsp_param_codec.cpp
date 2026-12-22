// uses-cert: stamp-file GOLD 76C2-DBFA-17FD-9182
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
// uses-cert: stamp GOLD CF3A-75AD-E9DA-4BA3
bool isPlain(char symbol)
{
    return symbol >= kFirstPrintable && symbol <= kLastPrintable;
}

/// The value of the member, which must be in range.
// uses-cert: stamp GOLD C96E-8FF3-3546-D7CD
std::expected<DspParamValue, ApiError> valueOf(const JsonObject& body)
{
    return body.decimal(keys::kValue).and_then([](double number) {
        return DspParamValue::make(number).transform_error(
            [](core::RangeError) { return ApiError::OutOfRange; });
    });
}

/// The write of an object.
// uses-cert: stamp GOLD 6192-2B60-88F3-A27B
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

// uses-cert: stamp GOLD FBC7-6274-1DD2-D536
std::expected<DspParamName, ApiError> DspParamName::make(
    std::string_view text)
{
    if (text.empty() || text.size() > kMaxDspParamNameBytes ||
        !std::ranges::all_of(text, isPlain)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return DspParamName(std::string(text));
}

// uses-cert: stamp GOLD A778-9C0E-FD08-329F
std::expected<DspParamWrite, ApiError> parseDspParamWrite(
    std::string_view body)
{
    return JsonReader::parse(body).and_then(writeOf);
}

// uses-cert: stamp GOLD 4D7E-ACA6-7900-0BCB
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
