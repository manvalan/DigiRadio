// uses-cert: stamp-file GOLD 8604-05FE-58CF-4CBA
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
// uses-cert: stamp GOLD C3BB-630A-5935-0C09
std::optional<core::GpioNumber> parseGpio(std::string_view text)
{
    const auto value = parseDecimal(text);
    // Checked before narrowing, which would wrap a larger number.
    if (!value || *value > core::kMaxGpioNumber) {
        return std::nullopt;
    }
    const auto gpio =
        core::GpioNumber::make(static_cast<std::uint8_t>(*value));
    if (!gpio || !isProbeGpio(*gpio)) {
        return std::nullopt;
    }
    return *gpio;
}

/// The level named by the text, low or high.
// uses-cert: stamp GOLD 322E-CD6A-8CF4-653C
std::optional<core::PinLevel> parseLevel(std::string_view text)
{
    const auto value = parseDecimal(text);
    if (!value
        || (*value != kProbeLevelLow && *value != kProbeLevelHigh)) {
        return std::nullopt;
    }
    return *value == kProbeLevelHigh ? core::PinLevel::High
                                     : core::PinLevel::Low;
}

/// The duration of a text that names a number of seconds in range.
// uses-cert: stamp GOLD 6ED9-2E2F-15CA-326C
std::optional<ProbeDuration> parseDuration(std::string_view text)
{
    const auto seconds = parseDecimal(text);
    if (!seconds) {
        return std::nullopt;
    }
    const auto duration =
        ProbeDuration::make(core::Delay<core::s>{*seconds});
    if (!duration) {
        return std::nullopt;
    }
    return *duration;
}

}  // namespace

// uses-cert: stamp GOLD EE15-1E49-86B8-E287
bool isProbeGpio(core::GpioNumber gpio) noexcept
{
    return gpio != kPinEnableAnalog && gpio != kPinBootButton
        && std::ranges::find(kProbeAllowedPins, gpio)
        != kProbeAllowedPins.end();
}

// uses-cert: stamp GOLD 2567-137F-72EF-B909
PlatformResult<ProbeRequest> ProbeRequest::parse(const ProbeFields& fields)
{
    const auto gpio = parseGpio(fields.gpio);
    const auto level = parseLevel(fields.level);
    const auto duration = parseDuration(fields.seconds);
    if (!gpio || !level || !duration) {
        return std::unexpected(PlatformError::BadArgument);
    }
    return ProbeRequest{*gpio, *level, *duration};
}

}  // namespace platform
