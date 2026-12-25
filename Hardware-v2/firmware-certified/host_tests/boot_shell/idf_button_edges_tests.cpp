// uses-cert: stamp-file GOLD 78DE-0EAB-DD01-F36C
/// @file
/// Host tests of the interrupt side of the button: what it watches, what a
/// refusal gives, and the edges written by a thread that stands for the
/// interrupt (also under TSan).

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <thread>

#include "boot/boot_constants.hpp"
#include "boot_shell/idf_button_edges.hpp"
#include "button_core/edges.hpp"

using boot::ButtonLevel;
using namespace button_test;

namespace {

/// The reader's buffer.
using Buffer = std::array<button::Edge, button::kEdgeSlots>;

/// A seam whose interrupt is the test.
// uses-cert: stamp GOLD 1B52-10D3-0A3E-A9ED
class FakeIsr final : public boot_shell::IEspGpioIsrApi {
public:
    /// Notes the pin and gives its ring, unless told to fail.
    // uses-cert: stamp GOLD 4D8D-A8C5-0DD6-E815
    [[nodiscard]] boot_shell::EspResult<button::EdgeRing*> watchBothEdges(
        std::uint8_t pin) override
    {
        note(pin);
        if (broken) {
            return std::unexpected(boot_shell::kEspFail);
        }
        return &ring;
    }

    /// Where the interrupt writes.
    button::EdgeRing ring{};
    /// Pin of the last call.
    std::uint8_t watched{0};
    /// Calls made.
    int calls{0};
    /// Whether the interrupt cannot be set.
    bool broken{false};

private:
    /// Keeps the call.
    // uses-cert: stamp GOLD 97B8-FAAB-7332-E4AD
    void note(std::uint8_t pin)
    {
        ++calls;
        watched = pin;
    }
};

}  // namespace

// uses-cert: stamp GOLD BD1F-F9E8-700F-83D7
TEST(IdfButtonEdges, TouchesNothingBeforeItIsArmed)
{
    FakeIsr isr;
    boot_shell::IdfButtonEdges edges{isr};
    Buffer out{};
    isr.ring.push(kUsPerMs, ButtonLevel::Pressed);

    EXPECT_EQ(edges.drain(out).count, 0U);
    EXPECT_EQ(isr.calls, 0);
}

// uses-cert: stamp GOLD 8107-944C-0F92-71E5
TEST(IdfButtonEdges, ArmingWatchesTheBootPinAndGivesItsEdges)
{
    FakeIsr isr;
    boot_shell::IdfButtonEdges edges{isr};
    Buffer out{};

    ASSERT_TRUE(edges.arm().has_value());
    isr.ring.push(kUsPerMs, ButtonLevel::Pressed);
    const auto batch = edges.drain(out);

    EXPECT_EQ(isr.watched, boot::kBootButtonGpio.value());
    ASSERT_EQ(batch.count, 1U);
    EXPECT_EQ(out.front().level, ButtonLevel::Pressed);
    EXPECT_EQ(out.front().at.fromOrigin().value(), kUsPerMs);
}

// uses-cert: stamp GOLD E4F1-D87A-77CB-4D48
TEST(IdfButtonEdges, AnInterruptThatCannotBeSetIsReported)
{
    FakeIsr isr;
    isr.broken = true;
    boot_shell::IdfButtonEdges edges{isr};
    Buffer out{};

    const auto armed = edges.arm();

    ASSERT_FALSE(armed.has_value());
    EXPECT_EQ(armed.error(), platform::PlatformError::Driver);
    EXPECT_EQ(edges.drain(out).count, 0U);
}

// uses-cert: stamp GOLD 5C99-F378-7516-2758
TEST(IdfButtonEdges, TheInterruptWritesWhileTheLoopReads)
{
    FakeIsr isr;
    boot_shell::IdfButtonEdges edges{isr};
    ASSERT_TRUE(edges.arm().has_value());
    std::atomic<bool> done{false};
    std::thread interrupt{[&] {
        writeIncreasing(isr.ring);
        done = true;
    }};
    Buffer out{};
    std::size_t seen = 0;
    while (!done) {
        seen += edges.drain(out).count;
    }
    interrupt.join();
    seen += edges.drain(out).count;

    EXPECT_GT(seen, 0U);
}
