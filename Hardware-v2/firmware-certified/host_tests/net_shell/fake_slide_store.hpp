// uses-cert: stamp-file GOLD 4C3D-EA67-3B79-221B
/// @file
/// Fake of the slide store.
#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <span>
#include <string>

#include "api/slide_store.hpp"

namespace net_shell_test {

/// What a test makes the store do.
// uses-cert: stamp GOLD 1512-EFA1-2489-C319
struct SlideScript {
    /// Failure of current(), when set.
    std::optional<api::PortFailure> missing;
    /// Bytes of the slide.
    std::string bytes;
    /// Format of the slide.
    api::ImageType type = api::ImageType::Jpeg;
    /// Offset from which the slide is gone, when set.
    std::optional<std::size_t> goneAt;
    /// Most bytes one read copies, when set.
    std::optional<std::size_t> mostPerRead;
};

/// A store that holds one slide in memory.
// uses-cert: stamp GOLD 93DF-FE09-E120-5D1B
class FakeSlideStore final : public api::ISlideStore {
public:
    /// What it holds and how it fails.
    SlideScript script;

    /// The slide of the script.
    // uses-cert: stamp GOLD 4212-8A62-E397-C0FD
    [[nodiscard]] std::expected<api::SlideInfo, api::PortFailure> current()
        const override
    {
        if (script.missing) {
            return std::unexpected(*script.missing);
        }
        return api::SlideInfo{api::SlideId{1}, script.type,
                              sizeOf(script.bytes.size())};
    }

    /// Copies from the slide of the script.
    [[nodiscard]] std::expected<core::Size<core::bytes>, api::PortFailure>
    // uses-cert: stamp GOLD A69C-23CF-29D3-08B0
    read(api::SlideId, core::Size<core::bytes> offset,
         std::span<std::byte> out) const override
    {
        const std::size_t from = offset.value();
        if (script.goneAt && from >= *script.goneAt) {
            return std::unexpected(api::PortFailure::NotFound);
        }
        return copyFrom(from, out);
    }

private:
    // uses-cert: stamp GOLD F519-8822-4631-A7C6
    static core::Size<core::bytes> sizeOf(std::size_t count)
    {
        return core::Size<core::bytes>{
            static_cast<core::Size<core::bytes>::Rep>(count)};
    }

    // uses-cert: stamp GOLD E4BF-B429-ED3B-413E
    core::Size<core::bytes> copyFrom(std::size_t from,
                                     std::span<std::byte> out) const
    {
        const std::size_t count = std::min(
            {out.size(), script.bytes.size() - from,
             script.mostPerRead.value_or(out.size())});
        std::ranges::copy(
            std::as_bytes(std::span{script.bytes}).subspan(from, count),
            out.begin());
        return sizeOf(count);
    }
};

}  // namespace net_shell_test
