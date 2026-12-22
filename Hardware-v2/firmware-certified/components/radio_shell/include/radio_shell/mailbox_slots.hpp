// uses-cert: stamp-file GOLD 45AC-7BD1-A270-73B5
/// @file
/// The requests held by the mailbox and what has become of each.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "radio/radio_command.hpp"
#include "radio/radio_service.hpp"
#include "radio/wait_time.hpp"
#include "radio_shell/mailbox_constants.hpp"
#include "radio_shell/radio_signals.hpp"

namespace radio_shell {

/// Names one request: its slot, and which use of the slot it is.
// uses-cert: stamp GOLD 8AB3-470A-48EB-DFF7
struct CommandTicket {
    /// The slot.
    ReplySlot slot;
    /// Order of arrival.
    std::uint32_t serial;
};

/// A command the radio task has taken.
// uses-cert: stamp GOLD AA2B-E9F7-7A5D-99CC
struct TakenCommand {
    /// Where its reply goes.
    CommandTicket ticket;
    /// What to do.
    radio::RadioCommand command;
};

/// The state of the requests. Not safe by itself: the mailbox locks it.
/// Each slot belongs to the caller that posted in it until that caller
/// collects or abandons it; only an abandoned running request is freed by
/// the radio task.
// uses-cert: stamp GOLD BC60-0DFE-08A7-C76E
class MailboxSlots {
public:
    /// The ticket the next request would get; empty when every slot is
    /// taken.
    [[nodiscard]] std::optional<CommandTicket> nextTicket() const noexcept;

    /// Holds the request under the ticket that nextTicket() gave.
    void post(const CommandTicket& ticket,
              const radio::RadioCommand& command,
              radio::Deadline deadline);

    /// Marks the oldest request still within its deadline as running.
    [[nodiscard]] std::optional<TakenCommand> claim(radio::Deadline now);

    /// Keeps the reply of a running request. False, and the slot freed,
    /// when its caller has left.
    [[nodiscard]] bool finish(ReplySlot slot,
                              const radio::CommandStatus& status);

    /// The reply, when it is there, and the slot freed with it.
    [[nodiscard]] std::optional<radio::CommandStatus> collect(
        ReplySlot slot);

    /// The caller leaves: a request not yet started will never start. The
    /// reply, when it came meanwhile.
    [[nodiscard]] std::optional<radio::CommandStatus> abandon(
        ReplySlot slot);

private:
    /// Where a request is.
    enum class SlotState : std::uint8_t {
        Free,
        Queued,
        Running,
        Abandoned,
        Done
    };

    /// One request.
    // uses-cert: stamp GOLD 3F79-6319-75BB-4151
    struct Slot {
        SlotState state = SlotState::Free;
        std::uint32_t serial = 0;
        radio::Deadline deadline{};
        radio::RadioCommand command{};
        std::optional<radio::CommandStatus> reply{};
    };

    /// The slot of that name.
    [[nodiscard]] Slot& at(ReplySlot slot) noexcept;

    /// The oldest queued request within its deadline, or null.
    [[nodiscard]] Slot* oldest(radio::Deadline now) noexcept;

    std::array<Slot, kRadioQueueDepth> slots_{};
    std::uint32_t nextSerial_ = 0;
};

}  // namespace radio_shell
