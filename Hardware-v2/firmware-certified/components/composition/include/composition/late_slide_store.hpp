// uses-cert: stamp-file GOLD DF57-1151-9484-AC59
/// @file
/// The slide store before and after the radio exists.
#pragma once

#include <atomic>
#include <cstddef>
#include <expected>
#include <span>

#include "api/slide_store.hpp"

namespace composition {

/// Stands for the slides of the radio until the start builds it. Before
/// attach() there is no slide: every call answers NotFound, as when no
/// service sends one, and touches nothing. After it, every call goes to the
/// store. The pointer is atomic: the web task reads while the start task
/// attaches.
// uses-cert: stamp GOLD 3290-FACE-4331-0195
class LateSlideStore final : public api::ISlideStore {
public:
    /// Sends every later call to the store; it must outlive this port.
    void attach(const api::ISlideStore& store) noexcept;

    /// The radio's slide, NotFound without a radio.
    [[nodiscard]] std::expected<api::SlideInfo, api::PortFailure> current()
        const override;

    /// The radio's bytes, NotFound without a radio.
    [[nodiscard]] std::expected<core::Size<core::bytes>, api::PortFailure>
    read(api::SlideId slide, core::Size<core::bytes> offset,
         std::span<std::byte> out) const override;

private:
    std::atomic<const api::ISlideStore*> store_{nullptr};
};

}  // namespace composition
