// uses-cert: stamp-file GOLD 2463-3BF2-6000-E891
/// @file
/// The RadioText.

#include "radio/rt_assembler.hpp"

namespace radio {

// uses-cert: stamp GOLD 49C1-FAD3-849D-3E99
RtChange RtAssembler::apply(const RdsGroup& group) noexcept
{
    if (group.code().type() != kRdsRtType ||
        group.quality(RdsBlockId::B) == BlockQuality::Rejected) {
        return RtChange::None;
    }
    const RtSegment segment = segmentOf(group);
    const std::uint16_t flag =
        group.word(RdsBlockId::B).value & kRtFlagMask;
    const RtLayout layout{segment.width, flag};
    const RtChange change = changeTo(layout);
    adopt(layout);
    buffer_.take(segment);
    publish();
    return change;
}

// uses-cert: stamp GOLD 9D92-D953-5EE7-CB98
RtChange RtAssembler::changeTo(const RtLayout& layout) const noexcept
{
    return layout_ && *layout_ != layout ? RtChange::Restarted
                                         : RtChange::None;
}

// uses-cert: stamp GOLD 00A3-C8AD-4D2A-7AF3
void RtAssembler::adopt(const RtLayout& layout) noexcept
{
    if (layout_ != layout) {
        reset();
        layout_ = layout;
    }
}

// uses-cert: stamp GOLD 21DE-3B06-D36A-EBAA
void RtAssembler::publish() noexcept
{
    if (const auto length = buffer_.wholeLength(layout_->width)) {
        length_ = *length;
        text_ = RadioText::fromEbuLatin(raw());
    }
}

// uses-cert: stamp GOLD CFEC-3AB0-0644-D4BA
std::optional<RadioText> RtAssembler::text() const noexcept
{
    return text_;
}

// uses-cert: stamp GOLD DAAA-9554-E172-523D
std::span<const std::byte> RtAssembler::raw() const noexcept
{
    return buffer_.characters().first(length_);
}

// uses-cert: stamp GOLD 2537-366A-1022-278F
void RtAssembler::reset() noexcept
{
    buffer_.clear();
    layout_.reset();
    text_.reset();
    length_ = 0;
}

}  // namespace radio
