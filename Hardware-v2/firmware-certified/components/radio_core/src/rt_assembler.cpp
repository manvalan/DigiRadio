// uses-cert: stamp-file GOLD F241-8EBD-41E7-0153
/// @file
/// The RadioText.

#include "radio/rt_assembler.hpp"

namespace radio {

// uses-cert: stamp GOLD 74B3-0FB6-3885-0099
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

// uses-cert: stamp GOLD 0935-6123-5B57-F633
RtChange RtAssembler::changeTo(const RtLayout& layout) const noexcept
{
    return layout_ && *layout_ != layout ? RtChange::Restarted
                                         : RtChange::None;
}

// uses-cert: stamp GOLD 36A1-8B51-03B3-2985
void RtAssembler::adopt(const RtLayout& layout) noexcept
{
    if (layout_ != layout) {
        reset();
        layout_ = layout;
    }
}

// uses-cert: stamp GOLD D270-76F2-C265-C02B
void RtAssembler::publish() noexcept
{
    if (const auto length = buffer_.wholeLength(layout_->width)) {
        length_ = *length;
        text_ = RadioText::fromEbuLatin(raw());
    }
}

// uses-cert: stamp GOLD DE71-3D52-97EE-0696
std::optional<RadioText> RtAssembler::text() const noexcept
{
    return text_;
}

// uses-cert: stamp GOLD F332-9DDD-E4E1-CA93
std::span<const std::byte> RtAssembler::raw() const noexcept
{
    return buffer_.characters().first(length_);
}

// uses-cert: stamp GOLD 0F62-932B-9A52-54F9
void RtAssembler::reset() noexcept
{
    buffer_.clear();
    layout_.reset();
    text_.reset();
    length_ = 0;
}

}  // namespace radio
