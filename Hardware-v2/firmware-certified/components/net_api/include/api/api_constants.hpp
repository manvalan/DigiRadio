// uses-cert: stamp-file GOLD 3B59-DF6A-9AAB-32E6
/// @file
/// Limits and tokens of the JSON exchanged with the app.
#pragma once

#include <cstddef>
#include <string_view>
#include <cstdint>

#include "core/quantity.hpp"

namespace api {

/// Bytes of the largest body of the routes that declare no limit of their
/// own purpose, and the limit of a parse that is given none.
constexpr core::Size<core::bytes> kMaxBodyBytes{2048};

/// Body limit of a route that states none.
constexpr core::Size<core::bytes> kDefaultBodyBytes{512};

/// Body limit of the audio profile routes.
constexpr core::Size<core::bytes> kProfileBodyBytes{2048};

/// Ten bands of the equalizer.
constexpr core::Size<core::bytes> kEqualizerBodyBytes{2048};

/// Eight stages of a correction.
constexpr core::Size<core::bytes> kOutputBodyBytes{2048};

/// Body limit of the alarm table routes.
constexpr core::Size<core::bytes> kAlarmBodyBytes{4096};

/// Body limit of the DSP features routes.
constexpr core::Size<core::bytes> kDspFeaturesBodyBytes{1024};

/// Deepest nesting of objects and arrays, the outer object included.
constexpr std::size_t kMaxDepth = 4;

/// Most members of one object.
constexpr std::size_t kMaxMembers = 32;

/// Token that opens a JSON object.
constexpr char kObjectOpen = '{';

/// Token that closes a JSON object.
constexpr char kObjectClose = '}';

/// Token that opens a JSON array.
constexpr char kArrayOpen = '[';

/// Token that closes a JSON array.
constexpr char kArrayClose = ']';

/// Token between two members or elements.
constexpr char kItemSeparator = ',';

/// Token between a member name and its value.
constexpr char kNameSeparator = ':';

/// Quote that opens and closes a JSON string.
constexpr char kQuote = '"';

/// Character that starts an escape inside a string.
constexpr char kEscape = '\\';

/// Letter of the escape written with a code point.
constexpr char kUnicodeEscape = 'u';

/// JSON literal of a true flag.
constexpr char kTrueLiteral[] = "true";

/// JSON literal of a false flag.
constexpr char kFalseLiteral[] = "false";

/// JSON literal of an absent value.
constexpr char kNullLiteral[] = "null";

/// Characters JSON allows between tokens.
constexpr char kSpaces[] = " \t\r\n";

/// Decimal digits of a number.
constexpr char kDigits[] = "0123456789";

/// First character a string may hold without an escape.
constexpr unsigned char kFirstPlainCharacter = 0x20;

/// Hexadecimal digits of a code point.
constexpr std::size_t kCodePointDigits = 4;

/// Base of the digits of a code point.
constexpr int kHexBase = 16;

/// First code point of the surrogates, which are refused.
constexpr unsigned kSurrogateFirst = 0xD800;

/// Last code point of the surrogates.
constexpr unsigned kSurrogateLast = 0xDFFF;

/// First code point that needs two UTF-8 bytes.
constexpr unsigned kUtf8TwoByteFirst = 0x80;

/// First code point that needs three UTF-8 bytes.
constexpr unsigned kUtf8ThreeByteFirst = 0x800;

/// Marker of the first byte of a two-byte UTF-8 sequence.
constexpr unsigned kUtf8TwoByteLead = 0xC0;

/// Marker of the first byte of a three-byte UTF-8 sequence.
constexpr unsigned kUtf8ThreeByteLead = 0xE0;

/// Marker of a UTF-8 continuation byte.
constexpr unsigned kUtf8Continuation = 0x80;

/// Payload bits of a UTF-8 continuation byte.
constexpr unsigned kUtf8PayloadBits = 6;

/// Mask of the payload of a UTF-8 continuation byte.
constexpr unsigned kUtf8PayloadMask = 0x3F;

/// Most decimals of a number that is written.
constexpr int kMaxDecimals = 2;

/// Most decimals of a number written finely, such as the Q of a filter.
constexpr int kFineDecimals = 3;

/// Significant digits a C++ stream prints by default.
constexpr int kGeneralDigits = 6;

/// Room for the longest double written without exponent.
constexpr std::size_t kDecimalBufferSize = 320;

/// Start of the escape of a control character below 256.
constexpr char kControlEscape[] = "\\u00";

/// Digits of a hexadecimal number.
constexpr char kHexDigits[] = "0123456789abcdef";

/// Bounds of a whole number of a request, both accepted.
// uses-cert: stamp GOLD 8C41-0076-8D68-72A7
struct IntegerRange {
    /// Smallest accepted value.
    std::int64_t min;
    /// Largest accepted value.
    std::int64_t max;
};

/// Frequencies of a tune request, in kHz, as the legacy firmware.
constexpr IntegerRange kFmKhzRange{64000, 108000};

/// Indexes of the Band III ensembles.
constexpr IntegerRange kDabIndexRange{0, 37};

/// Values of the antenna capacitor override.
constexpr IntegerRange kAntcapRange{0, 128};

/// Identifiers of DAB services and components.
constexpr IntegerRange kDabIdRange{0, UINT32_MAX};

/// Whole numbers that fit 32 bits: frequencies, identifiers and positions
/// of the station requests, which the station domain then checks.
constexpr IntegerRange kWordRange{0, UINT32_MAX};

/// Bounds of a decimal number of a request, both accepted.
// uses-cert: stamp GOLD 5363-87A5-DFD2-4627
struct DecimalRange {
    /// Smallest accepted value.
    double min;
    /// Largest accepted value.
    double max;
};

/// Gains and master volume, in dB, as the legacy firmware.
constexpr DecimalRange kGainDbRange{-96, 12};

/// Centre frequencies of the bands, in whole Hz.
constexpr DecimalRange kEqCenterHzRange{20, 20000};

/// Quality factors of the bands.
constexpr DecimalRange kEqQRange{0.2, 10};

/// Levels of the enhancements.
constexpr IntegerRange kEnhanceLevelRange{0, 100};

/// Bands of the equalizer.
constexpr std::size_t kEqBandCount = 6;

/// Longest time, in milliseconds, a port of the HTTP layer may take to
/// answer. Implementers must respect it and answer Timeout past it, since a
/// handler waits for its port calls only: one, or three for the station
/// recall (see api/station_recaller.hpp).
constexpr std::uint32_t kPortReplyTimeoutMs = 2000;

/// Most checks of a diagnostic report.
constexpr std::size_t kMaxDiagChecks = 32;

/// Most task stacks of a diagnostic report.
constexpr std::size_t kMaxDiagTasks = 16;

/// Text the caller sends to confirm the format of the filesystem.
constexpr std::string_view kFsFormatConfirmation = "erase-filesystem";

}  // namespace api
