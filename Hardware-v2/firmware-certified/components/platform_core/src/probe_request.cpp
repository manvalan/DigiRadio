// uses-cert: stamp-file GOLD ED78-D02E-A48B-9E93
/// @file
/// Strict parsing of a probe request.
#include "platform/probe_request.hpp"

#include <algorithm>
#include <charconv>
#include <optional>
#include <system_error>

#include "platform/board_constants.hpp"
#include "platform/probe_constants.hpp"

namespace platform {

namespace {

/// False for an empty text and for a number written with a leading zero.
// uses-cert: stamp GOLD 74FF-2D19-FF6F-BFF0
bool hasCanonicalStart(std::string_view text)
{
    return !text.empty() && (text.size() == 1 || text.front() != '0');
}

/// Value of a canonical decimal text: one to kProbeMaxDigits digits, with
/// no leading zero unless the text is just "0".
// uses-cert: stamp GOLD B020-2B98-B91A-C04C
std::optional<std::uint32_t> parseDecimal(std::string_view text)
{
    if (text.size() > kProbeMaxDigits || !hasCanonicalStart(text)) {
        return std::nullopt;
    }
    std::uint32_t value = 0;
    const char* const end = text.data() + text.size();
    const auto [stop, error] =
        std::from_chars(text.data(), end, value, kDecimalBase);
    if (error != std::errc{} || stop != end) {
        return std::nullopt;
    }
    return value;
}

/// The GPIO named by the text, when a probe may drive it.
// uses-cert: stamp GOLD 82E0-B44E-2523-D0ED
std::optional<std::uint8_t> parseGpio(std::string_view text)
{
    const auto value = parseDecimal(text);
    if (!value || !isProbeGpio(*value)) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>(*value);
}

/// The level named by the text, low or high.
// uses-cert: stamp GOLD BDD3-18D2-C59C-A918
std::optional<std::uint8_t> parseLevel(std::string_view text)
{
    const auto value = parseDecimal(text);
    if (!value
        || (*value != kProbeLevelLow && *value != kProbeLevelHigh)) {
        return std::nullopt;
    }
    return static_cast<std::uint8_t>(*value);
}

/// Milliseconds of a text that names a number of seconds in range.
// uses-cert: stamp GOLD 75CE-0D34-CF1A-6012
std::optional<std::uint32_t> parseDurationMs(std::string_view text)
{
    const auto seconds = parseDecimal(text);
    if (!seconds || *seconds < ProbeDurationRange::kMin.value()
        || *seconds > ProbeDurationRange::kMax.value()) {
        return std::nullopt;
    }
    return *seconds * kMillisPerSecond;
}

}  // namespace

// uses-cert: stamp GOLD 0BBF-D18F-0F4B-0192
bool isProbeGpio(std::uint32_t gpio) noexcept
{
    return gpio != kPinEnableAnalog && gpio != kPinBootButton
        && std::ranges::find(kProbeAllowedPins, gpio)
        != kProbeAllowedPins.end();
}

// uses-cert: stamp GOLD 7F4C-35BA-D2B7-2810
PlatformResult<ProbeRequest> ProbeRequest::parse(const ProbeFields& fields)
{
    const auto gpio = parseGpio(fields.gpio);
    const auto level = parseLevel(fields.level);
    const auto durationMs = parseDurationMs(fields.seconds);
    if (!gpio || !level || !durationMs) {
        return std::unexpected(PlatformError::BadArgument);
    }
    return ProbeRequest{*gpio, *level, *durationMs};
}

}  // namespace platform
