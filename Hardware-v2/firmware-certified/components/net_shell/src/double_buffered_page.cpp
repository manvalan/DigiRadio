// uses-cert: stamp-file GOLD 8E07-125B-E8E4-CA9F
/// @file
/// The hand-over of a staged page from the loader task to the server task.

#include "net_shell/double_buffered_page.hpp"

#include <algorithm>

namespace net_shell {

namespace {

/// The index of a buffer slot.
// uses-cert: stamp GOLD 221C-9B17-8D2F-A8F5
std::size_t indexOf(PageSlot slot) noexcept
{
    return slot == PageSlot::First ? 0 : 1;
}

}  // namespace

// uses-cert: stamp GOLD 284E-3DDE-87F3-0872
DoubleBufferedPage::DoubleBufferedPage(PageImage builtIn,
                                       std::span<std::byte> first,
                                       std::span<std::byte> second) noexcept
    : builtIn_(builtIn), buffers_{Buffer{.room = first},
                                  Buffer{.room = second}}
{
}

// uses-cert: stamp GOLD D625-52B6-B504-DA62
StageResult DoubleBufferedPage::stage(const PageImage& image) noexcept
{
    if (staged_.load(std::memory_order_acquire) != PageSlot::None) {
        return StageResult::Busy;
    }
    const PageSlot slot = freeSlot();
    Buffer& buffer = buffers_[indexOf(slot)];
    if (image.body().size() > buffer.room.size()) {
        return StageResult::TooLarge;
    }
    std::ranges::copy(image.body(), buffer.room.begin());
    buffer.used = image.body().size();
    buffer.tag = image.tag();
    staged_.store(slot, std::memory_order_release);
    return StageResult::Staged;
}

// uses-cert: stamp GOLD DFEC-102C-3411-C49B
TaggedPage DoubleBufferedPage::current() const noexcept
{
    const PageSlot staged = staged_.load(std::memory_order_acquire);
    if (staged != PageSlot::None) {
        published_.store(staged, std::memory_order_relaxed);
        staged_.store(PageSlot::None, std::memory_order_release);
    }
    return pageIn(published_.load(std::memory_order_relaxed));
}

// uses-cert: stamp GOLD C003-D0ED-0CEF-3568
std::span<const std::byte> DoubleBufferedPage::page() const noexcept
{
    return current().bytes;
}

// uses-cert: stamp GOLD 7224-CABB-FEF1-3CB0
TaggedPage DoubleBufferedPage::pageIn(PageSlot slot) const noexcept
{
    if (slot == PageSlot::BuiltIn) {
        return {builtIn_.body(), builtIn_.tag()};
    }
    const Buffer& buffer = buffers_[indexOf(slot)];
    return {buffer.room.first(buffer.used), buffer.tag};
}

// uses-cert: stamp GOLD 14AE-0B88-D0DA-9CEA
PageSlot DoubleBufferedPage::freeSlot() const noexcept
{
    // Seen after the acquire of staged_ == None, so the server's last
    // switch is visible here.
    return published_.load(std::memory_order_relaxed) == PageSlot::First
               ? PageSlot::Second
               : PageSlot::First;
}

}  // namespace net_shell
