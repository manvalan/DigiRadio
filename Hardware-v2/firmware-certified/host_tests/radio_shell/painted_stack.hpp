// uses-cert: stamp-file GOLD 4629-50BA-5824-F5E6
/// @file
/// A thread stack of a chosen size over a guard page, painted before the
/// thread runs, so that the deepest byte the thread wrote can be found.
#pragma once

#include <pthread.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cstddef>
#include <cstring>
#include <functional>
#include <span>

#include "stack_test_constants.hpp"

namespace radio_shell_test {

/// One stack for one thread at a time. A thread that goes past its bottom
/// writes the guard page and the process dies of SIGSEGV, as a FreeRTOS
/// task dies of its stack guard: run it inside a death test.
// uses-cert: stamp GOLD 7B0E-90E9-2F3B-2314
class PaintedStack {
public:
    /// Maps the guard page and size bytes above it, and paints them.
    // uses-cert: stamp GOLD FFC2-259D-9D5D-43C3
    explicit PaintedStack(std::size_t size)
        : page_(static_cast<std::size_t>(sysconf(_SC_PAGESIZE))),
          size_(size)
    {
        void* const mapped = mmap(nullptr, page_ + size_,
                                  PROT_READ | PROT_WRITE,
                                  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        base_ = static_cast<std::byte*>(mapped);
        mprotect(base_, page_, PROT_NONE);
        std::memset(base_ + page_, kStackPaint, size_);
    }

    /// One mapping, one owner.
    PaintedStack(const PaintedStack&) = delete;
    /// One mapping, one owner.
    PaintedStack& operator=(const PaintedStack&) = delete;

    /// Gives the mapping back.
    // uses-cert: stamp GOLD 96ED-30CC-3972-7461
    ~PaintedStack() { munmap(base_, page_ + size_); }

    /// Runs work on a new thread over this stack and waits for its end;
    /// whether the thread ran there.
    // uses-cert: stamp GOLD D0BD-F9FF-9AF7-21D8
    [[nodiscard]] bool host(std::function<void()>& work)
    {
        pthread_attr_t attributes{};
        pthread_attr_init(&attributes);
        pthread_t thread{};
        const bool ran =
            pthread_attr_setstack(&attributes, base_ + page_, size_) == 0 &&
            pthread_create(&thread, &attributes, &PaintedStack::enter,
                           &work) == 0 &&
            pthread_join(thread, nullptr) == 0;
        pthread_attr_destroy(&attributes);
        return ran;
    }

    /// Bytes at the bottom of the stack that no thread wrote.
    // uses-cert: stamp GOLD 04D2-DA3D-9F71-4B18
    [[nodiscard]] std::size_t untouched() const
    {
        const std::span<const std::byte> bytes(base_ + page_, size_);
        std::size_t clean = 0;
        while (clean < bytes.size() &&
               bytes[clean] == std::byte{kStackPaint}) {
            ++clean;
        }
        return clean;
    }

    /// Bytes of the stack some thread wrote, from its top down to the
    /// deepest byte reached.
    // uses-cert: stamp GOLD A193-7DD8-A44F-3B68
    [[nodiscard]] std::size_t used() const { return size_ - untouched(); }

private:
    /// The entry of the thread: the work it was given.
    // uses-cert: stamp GOLD DBD7-B52A-FD1B-6782
    static void* enter(void* work)
    {
        (*static_cast<std::function<void()>*>(work))();
        return nullptr;
    }

    std::size_t page_;
    std::size_t size_;
    std::byte* base_{nullptr};
};

}  // namespace radio_shell_test
