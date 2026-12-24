// uses-cert: stamp-file GOLD 815F-0EBA-F1C9-D196
/// @file
/// The dynamic label as it stands.

#include "radio/dynamic_label_state.hpp"

#include <variant>

#include "radio/dab_text.hpp"

namespace radio {

// uses-cert: stamp GOLD 0F28-7B4C-7745-B84C
void DynamicLabelState::apply(const DlsBlock& block) noexcept
{
    std::visit([this](const auto& each) { take(each); }, block);
}

// uses-cert: stamp GOLD C303-C3BA-BC10-1083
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

// uses-cert: stamp GOLD ADC0-162E-03EE-6D0D
void DynamicLabelState::clear() noexcept
{
    message_.reset();
    tags_.reset();
}

// uses-cert: stamp GOLD EAB1-6CB3-ED8B-AB62
void DynamicLabelState::take(const DlsMessage& message) noexcept
{
    if (message_ != message) {
        tags_.reset();
    }
    message_ = message;
}

// uses-cert: stamp GOLD AC65-526C-F756-6D44
void DynamicLabelState::take(const DlsRemove&) noexcept
{
    clear();
}

// uses-cert: stamp GOLD 961D-95B1-E4A1-5052
void DynamicLabelState::take(const DlPlusCommand& command) noexcept
{
    if (message_ && command.link == message_->toggle) {
        tags_ = command;
    }
}

}  // namespace radio
