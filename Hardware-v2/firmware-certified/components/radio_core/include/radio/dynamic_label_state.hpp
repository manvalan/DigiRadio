// uses-cert: stamp-file GOLD D77A-867E-49EE-A971
/// @file
/// The dynamic label as it stands.
#pragma once

#include <optional>

#include "radio/dls.hpp"
#include "radio/item_tags.hpp"
#include "radio/utf8_text.hpp"

namespace radio {

/// What is shown of a dynamic label.
// uses-cert: stamp GOLD C58C-D6F0-2519-365C
struct DynamicLabelView {
    Utf8Text<kDlsUtf8Bytes> text{};
    ItemTags item{};

    /// Same texts.
    [[nodiscard]] bool operator==(const DynamicLabelView&) const = default;
};

/// The current message and its DL Plus tags.
// uses-cert: stamp GOLD FB9F-1810-FEDA-2758
class DynamicLabelState {
public:
    /// Takes one block: a new message drops the tags of the old one, a
    /// removal drops both, tags count only when linked to the message.
    void apply(const DlsBlock& block) noexcept;

    /// The texts; title and artist only while the item runs.
    [[nodiscard]] DynamicLabelView view() const noexcept;

    /// Forgets everything.
    void clear() noexcept;

private:
    void take(const DlsMessage& message) noexcept;
    void take(const DlsRemove& removal) noexcept;
    void take(const DlPlusCommand& command) noexcept;

    std::optional<DlsMessage> message_;
    std::optional<DlPlusCommand> tags_;
};

}  // namespace radio
