// uses-cert: stamp-file GOLD 5F3F-AEDD-D7F0-C571
/// @file
/// Queries, bodies and answers of the routes of the trial image.

#include "api/trial_codec.hpp"

#include <array>
#include <charconv>
#include <cstddef>
#include <system_error>

#include "api/json_builder.hpp"
#include "api/json_reader.hpp"
#include "api/trial_constants.hpp"

namespace api {

namespace {

/// The value of a member, a number or a text; nothing when it is neither.
// uses-cert: stamp GOLD 3C1C-08C1-D559-AD00
std::optional<std::uint16_t> memberOf(const JsonObject& object,
                                      std::string_view name)
{
    if (const auto number = object.integer(name)) {
        if (*number < 0 || *number > kLargestWord) {
            return std::nullopt;
        }
        return static_cast<std::uint16_t>(*number);
    }
    const auto text = object.text(name);
    return text ? parseTrialNumber(*text) : std::nullopt;
}

/// "0x" and four upper-case hexadecimal digits.
// uses-cert: stamp GOLD 8485-2FFA-4C27-A605
std::string hexOf(std::uint16_t value)
{
    std::array<char, kHexTextChars> text{'0', 'x', '0', '0', '0', '0'};
    std::array<char, kHexTextChars> digits{};
    const auto end = std::to_chars(digits.begin(), digits.end(), value,
                                   kHexBase).ptr;
    const auto count = static_cast<std::size_t>(end - digits.begin());
    for (std::size_t index = 0; index < count; ++index) {
        const char digit = digits[index];
        text[kHexTextChars - count + index] =
            digit >= 'a' ? static_cast<char>(digit - 'a' + 'A') : digit;
    }
    return std::string(text.begin(), text.end());
}

/// The members of one property.
// uses-cert: stamp GOLD 12F2-0E97-B650-E9A7
JsonBuilder propertyObject(const TrialProperty& property)
{
    JsonBuilder object;
    object.addUnsigned(kTrialAddrName, property.address);
    object.addUnsigned(kTrialValueName, property.value);
    object.addText(kTrialHexName, hexOf(property.value));
    return object;
}

/// The writes of one band, oldest first.
// uses-cert: stamp GOLD 9466-20C7-7451-C341
JsonArrayBuilder writesArray(const TrialBandWrites& writes)
{
    JsonArrayBuilder list;
    for (std::size_t index = 0; index < writes.count; ++index) {
        list.addObject(propertyObject(writes.items[index]));
    }
    return list;
}

/// Adds the member when there is a value, null when there is none.
// uses-cert: stamp GOLD 4D8E-8664-0F4C-17C1
void addOptional(JsonBuilder& object, std::string_view name,
                 std::optional<std::uint8_t> value)
{
    if (value) {
        object.addUnsigned(name, *value);
        return;
    }
    object.addNull(name);
}

/// RSSI, SNR and CNR.
// uses-cert: stamp GOLD 4A53-0D54-29A7-15EF
JsonBuilder levelsObject(const TrialLevels& levels)
{
    JsonBuilder object;
    object.addSigned(kTrialRssi, levels.rssi);
    object.addSigned(kTrialSnr, levels.snr);
    object.addSigned(kTrialCnr, levels.cnr);
    return object;
}

/// Every field of DAB_DIGRAD_STATUS the radio reads.
// uses-cert: stamp GOLD 4DEF-62EE-459F-8EA6
JsonBuilder dabObject(const TrialDabSignal& dab)
{
    JsonBuilder object = levelsObject(dab.levels);
    object.addUnsigned(kTrialFic, dab.fic.quality);
    object.addUnsigned(kTrialFibErrors, dab.fic.fibErrors);
    object.addBool(kTrialFicErrors, JsonBool{dab.fic.errors});
    object.addBool(kTrialAcq, JsonBool{dab.lock.acquired});
    object.addBool(kTrialValid, JsonBool{dab.lock.valid});
    addOptional(object, kTrialFastDetect, dab.lock.fastDetect);
    object.addUnsigned(kTrialTuneIndex, dab.lock.index);
    return object;
}

/// Every field of FM_RSQ_STATUS the radio reads.
// uses-cert: stamp GOLD 4A3E-5D06-82F6-DE72
JsonBuilder fmObject(const TrialFmSignal& fm)
{
    JsonBuilder object = levelsObject(fm.levels);
    object.addSigned(kTrialFreqOffset, fm.freqOffset);
    addOptional(object, kTrialMultipath, fm.multipath);
    object.addBool(kTrialValid, JsonBool{fm.valid});
    return object;
}

}  // namespace

// uses-cert: stamp GOLD 34E8-C239-4C80-526E
std::optional<std::uint16_t> parseTrialNumber(std::string_view text) noexcept
{
    const bool hex = text.starts_with(kHexPrefix);
    const std::string_view digits =
        hex ? text.substr(kHexPrefix.size()) : text;
    std::uint16_t value = 0;
    const char* const end = digits.data() + digits.size();
    const auto read = std::from_chars(digits.data(), end, value,
                                      hex ? kHexBase : kTrialDecimalBase);
    if (digits.empty() || read.ec != std::errc{} || read.ptr != end) {
        return std::nullopt;
    }
    return value;
}

// uses-cert: stamp GOLD 9719-69E2-1F7C-3DBB
std::optional<std::uint16_t> parseTrialQueryAddress(
    std::string_view query) noexcept
{
    while (!query.empty()) {
        const std::size_t end = query.find(kTrialPairEnd);
        const std::string_view pair = query.substr(0, end);
        const std::size_t equals = pair.find(kTrialPairValue);
        if (pair.substr(0, equals) == kTrialAddrName &&
            equals != std::string_view::npos) {
            return parseTrialNumber(pair.substr(equals + 1));
        }
        query = end == std::string_view::npos ? std::string_view{}
                                              : query.substr(end + 1);
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 3253-D743-DDBB-65F5
std::optional<TrialProperty> parseTrialWrite(std::string_view body)
{
    const auto object = JsonReader::parse(body);
    if (!object) {
        return std::nullopt;
    }
    const auto address = memberOf(*object, kTrialAddrName);
    const auto value = memberOf(*object, kTrialValueName);
    if (!address || !value) {
        return std::nullopt;
    }
    return TrialProperty{*address, *value};
}

// uses-cert: stamp GOLD E2D2-C3F3-1FE9-CA70
std::string serializeTrialProperty(const TrialProperty& property)
{
    return propertyObject(property).str();
}

// uses-cert: stamp GOLD 1ECA-0E3B-1289-04D5
std::string serializeTrialWrite(const TrialWrite& write)
{
    JsonBuilder object = propertyObject(write.property);
    object.addText(kTrialBandName, write.band == TunerBand::Fm
                                       ? kTrialFmName
                                       : kTrialDabName);
    return object.str();
}

// uses-cert: stamp GOLD 83D9-0908-4386-E659
std::string serializeTrialRssi(std::int16_t q8)
{
    JsonBuilder object;
    object.addSigned(kTrialRssiQ8Name, q8);
    object.addFineDecimal(kTrialRssiName, q8 / kRssiQ8PerDb);
    return object.str();
}

// uses-cert: stamp GOLD 931A-F6F0-E09D-7A84
std::string serializeTrialState(const PropertyTrialState& state)
{
    JsonBuilder object;
    object.addBool(kTrialFallbackName, JsonBool{state.fallback});
    object.addArray(kTrialFmName, writesArray(state.fm));
    object.addArray(kTrialDabName, writesArray(state.dab));
    return object.str();
}

// uses-cert: stamp GOLD 3BAE-3D66-2531-FBF7
std::string serializeTrialSignal(const TrialSignal& signal)
{
    JsonBuilder object;
    if (signal.dab) {
        object.addObject(kTrialDabName, dabObject(*signal.dab));
    }
    if (signal.fm) {
        object.addObject(kTrialFmName, fmObject(*signal.fm));
    }
    return object.str();
}

}  // namespace api
