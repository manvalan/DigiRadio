// uses-cert: stamp-file GOLD 4D35-37B3-24DE-1DB4
/// @file
/// Title and artist that DL Plus marks in a message.
#pragma once

#include "radio/dls.hpp"
#include "radio/dls_constants.hpp"
#include "radio/utf8_text.hpp"

namespace radio {

/// Title and artist; an empty text means there is none.
// uses-cert: stamp GOLD 57D7-7F2E-D7F5-8DBC
struct ItemTags {
    Utf8Text<kDlsUtf8Bytes> title{};
    Utf8Text<kDlsUtf8Bytes> artist{};

    /// Same texts.
    [[nodiscard]] bool operator==(const ItemTags&) const = default;
};

/// The objects the command marks in the message. Positions count the
/// characters before control codes are taken out. A tag past the end and
/// a delete object leave the text empty; a dummy object is ignored.
[[nodiscard]] ItemTags itemTagsOf(const DlsMessage& message,
                                  const DlPlusCommand& command) noexcept;

}  // namespace radio
