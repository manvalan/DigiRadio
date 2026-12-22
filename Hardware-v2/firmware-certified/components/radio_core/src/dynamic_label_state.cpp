// uses-cert: stamp-file GOLD F556-D884-1B39-CDB9
/// @file
/// The dynamic label as it stands.

#include "radio/dynamic_label_state.hpp"

#include <variant>

#include "radio/dab_text.hpp"

namespace radio {

// uses-cert: stamp GOLD F892-3D9F-5FC0-32FB
void DynamicLabelState::apply(const DlsBlock& block) noexcept
{
    std::visit([this](const auto& each) { take(each); }, block);
}

// uses-cert: stamp GOLD 0133-595A-0212-063F
DynamicLabelView DynamicLabelState::view() const noexcept
{
    DynamicLabelView view;
    if (!message_) {
        return view;
    }
    view.text = decodeText<kDlsUtf8Bytes>(message_->bytes.view(),
                                          message_->charset);
    if (tags_ && tags_->running == ItemRunning::Running) {
        view.item = itemTagsOf(*message_, *tags_);
    }
    return view;
}

// uses-cert: stamp GOLD 17A9-2D8C-2301-ABFC
void DynamicLabelState::clear() noexcept
{
    message_.reset();
    tags_.reset();
}

// uses-cert: stamp GOLD C008-1324-3327-C7B8
void DynamicLabelState::take(const DlsMessage& message) noexcept
{
    if (message_ != message) {
        tags_.reset();
    }
    message_ = message;
}

// uses-cert: stamp GOLD 6D79-8BF1-EDDA-3E98
void DynamicLabelState::take(const DlsRemove&) noexcept
{
    clear();
}

// uses-cert: stamp GOLD 4E48-22EB-D599-15AD
void DynamicLabelState::take(const DlPlusCommand& command) noexcept
{
    if (message_ && command.link == message_->toggle) {
        tags_ = command;
    }
}

}  // namespace radio
