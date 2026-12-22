// uses-cert: stamp-file GOLD 3E10-A20E-76BB-DF25
/// @file
/// Reading U14 in steps.

#include "dsp/u14_read_job.hpp"

#include <algorithm>
#include <span>

#include "dsp/u14_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD A1BC-F7B6-A9EA-3F17
void U14ReadJob::start(core::Size<core::bytes> length)
{
    buffer_.assign(static_cast<std::size_t>(length.value()), 0);
    next_ = 0;
    signature_.reset();
}

// uses-cert: stamp GOLD 49A3-7789-D2FE-1DB6
std::expected<U14Progress, U14Error> U14ReadJob::step()
{
    if (!signature_) {
        return probe().transform([this] {
            return signature_->recognised() ? U14Progress::More
                                            : U14Progress::Done;
        });
    }
    if (next_ < buffer_.size()) {
        return chunk().transform([] { return U14Progress::More; });
    }
    return confirm().transform([] { return U14Progress::Done; });
}

// uses-cert: stamp GOLD 7111-56AB-DD70-FC43
U14Sample U14ReadJob::sample() const
{
    return {signature_.value_or(U14Signature{std::byte{0}}),
        std::span{buffer_}.first(next_)};
}

// uses-cert: stamp GOLD 9D4D-6230-7E13-024E
core::Ratio<core::percent> U14ReadJob::done() const
{
    if (buffer_.empty()) {
        return core::Ratio<core::percent>{0};
    }
    const auto share = static_cast<std::int32_t>(
        next_ * kU14WholePercent / buffer_.size());
    return core::Ratio<core::percent>{share};
}

/// The status is read only to refuse a line that floats after a good
/// signature.
// uses-cert: stamp GOLD E87B-D4D5-0E0E-438F
std::expected<void, U14Error> U14ReadJob::probe()
{
    const auto signature = eeprom_.signature();
    if (!signature) {
        return std::unexpected(signature.error());
    }
    signature_ = *signature;
    if (!signature->recognised()) {
        return {};
    }
    return eeprom_.status().transform([](const U14Status&) {});
}

// uses-cert: stamp GOLD 9FCA-8972-4DDA-15DA
std::expected<void, U14Error> U14ReadJob::chunk()
{
    const std::size_t count =
        std::min(kU14ReadChunkBytes, buffer_.size() - next_);
    const auto out = std::span{buffer_}.subspan(next_, count);
    const core::Size<core::bytes> offset{static_cast<std::int64_t>(next_)};
    const auto read = U14Address::at(offset).and_then(
        [this, out](U14Address at) { return eeprom_.read(at, out); });
    if (read) {
        next_ += count;
    }
    return read;
}

// uses-cert: stamp GOLD 7C50-135E-7713-BC29
std::expected<void, U14Error> U14ReadJob::confirm()
{
    const auto again = eeprom_.signature();
    if (!again) {
        return std::unexpected(again.error());
    }
    if (*again != *signature_) {
        return std::unexpected(U14Error::WrongSignature);
    }
    return {};
}

}  // namespace dsp
