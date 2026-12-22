// uses-cert: stamp-file GOLD F0CA-87E0-79AE-56C6
/// @file
/// The segments of one MOT object.

#include "radio/mot_object.hpp"

namespace radio {

// uses-cert: stamp GOLD 7D2C-1FD6-1562-06C4
MotObject::MotObject(TransportId id, const MotHeader& header) noexcept
    : id_(id), header_(header)
{
}

// uses-cert: stamp GOLD F7B4-BF1D-8D66-4E47
bool MotObject::has(SegmentNumber number) const noexcept
{
    return received_[number.value()];
}

// uses-cert: stamp GOLD B806-931F-4E5B-8CC9
RadioResult<core::Size<core::bytes>> MotObject::place(
    const MscGroup& group) noexcept
{
    const auto offset = group.end == SegmentEnd::Last ? lastOffset(group)
                                                      : plainOffset(group);
    if (!offset) {
        return std::unexpected(RadioError::BadReply);
    }
    note(group);
    return core::Size<core::bytes>(static_cast<std::int64_t>(*offset));
}

// uses-cert: stamp GOLD AD2B-1060-3E91-E0D2
ObjectProgress MotObject::progress() const noexcept
{
    const bool whole = layout_.last &&
                       received_.count() == *layout_.last + 1 &&
                       filled_ == bodyBytes();
    return whole ? ObjectProgress::Complete : ObjectProgress::Partial;
}

// uses-cert: stamp GOLD 2959-4161-847E-C277
TransportId MotObject::id() const noexcept
{
    return id_;
}

// uses-cert: stamp GOLD 081B-F2A4-313B-C467
const MotHeader& MotObject::header() const noexcept
{
    return header_;
}

// uses-cert: stamp GOLD 5A43-6554-088D-F214
std::size_t MotObject::bodyBytes() const noexcept
{
    return static_cast<std::size_t>(header_.body.value());
}

// uses-cert: stamp GOLD 1060-E204-658A-ED04
std::optional<std::size_t> MotObject::lastOffset(
    const MscGroup& group) const noexcept
{
    const std::size_t number = group.number.value();
    const std::size_t length = group.segment.size();
    if (layout_.last || length == 0 || length > bodyBytes() ||
        (received_ >> number).any()) {
        return std::nullopt;
    }
    const std::size_t offset = bodyBytes() - length;
    if (layout_.size && offset != number * *layout_.size) {
        return std::nullopt;
    }
    return offset;
}

// uses-cert: stamp GOLD 4FA6-3838-48E2-40C4
std::optional<std::size_t> MotObject::plainOffset(
    const MscGroup& group) const noexcept
{
    const std::size_t number = group.number.value();
    const std::size_t length = group.segment.size();
    if (length == 0 || layout_.size.value_or(length) != length ||
        (layout_.last && number > *layout_.last)) {
        return std::nullopt;
    }
    const std::size_t offset = number * length;
    if (offset + length > bodyBytes()) {
        return std::nullopt;
    }
    return offset;
}

// uses-cert: stamp GOLD 4A27-228E-9A5D-F8F7
void MotObject::note(const MscGroup& group) noexcept
{
    const std::size_t number = group.number.value();
    if (group.end == SegmentEnd::Last) {
        layout_.last = number;
    } else {
        layout_.size = group.segment.size();
    }
    received_.set(number);
    filled_ += group.segment.size();
}

}  // namespace radio
