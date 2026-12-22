// uses-cert: stamp-file GOLD 62D4-4800-94BD-0508
/// @file
/// Title and artist that DL Plus marks in a message.
#pragma once

#include "radio/dls.hpp"
#include "radio/dls_constants.hpp"
#include "radio/utf8_text.hpp"

namespace radio {

/// Title and artist; an empty text means there is none.
// uses-cert: stamp GOLD 6F10-EE62-C8A2-6136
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
