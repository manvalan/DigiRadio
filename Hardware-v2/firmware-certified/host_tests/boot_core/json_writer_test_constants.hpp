// uses-cert: stamp-file GOLD 4FDA-C046-DEE3-4A40
/// @file
/// Values used only by the tests of the JSON writer.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace boot_test {

/// The null character, a text of one byte.
constexpr std::string_view kNulText{"\0", 1};

/// The line feed.
constexpr std::string_view kLineFeedText{"\n"};

/// The last control character.
constexpr std::string_view kLastControlText{"\x1F"};

/// The quoted form of the null character.
constexpr char kQuotedNul[] = R"("\u0000")";

/// The quoted form of the line feed.
constexpr char kQuotedLineFeed[] = R"("\u000a")";

/// The quoted form of the last control character.
constexpr char kQuotedLastControl[] = R"("\u001f")";

/// The quoted form of the quote.
constexpr char kQuotedQuote[] = R"("\"")";

/// The quoted form of the backslash.
constexpr char kQuotedBackslash[] = R"("\\")";

/// A text with nothing to escape: a space, a slash and a UTF-8 letter.
constexpr char kPlainText[] = "Radio 1/è";

/// The quoted form of kPlainText.
constexpr char kQuotedPlainText[] = "\"Radio 1/è\"";

/// Longest text the recogniser of the tests accepts, in bytes.
constexpr std::size_t kWriterTextLimit = 64;

/// Containers the recogniser of the tests lets open.
constexpr std::uint8_t kWriterDepthLimit = 4;

/// Members the recogniser of the tests accepts.
constexpr std::uint16_t kWriterMemberLimit = 8;

}  // namespace boot_test
