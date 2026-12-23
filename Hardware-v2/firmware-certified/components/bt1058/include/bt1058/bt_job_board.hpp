// uses-cert: stamp-file GOLD A8C2-457B-94FF-A1F5
/// @file
/// Where the tasks that ask for an order and the task of the BT1058 meet.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>

#include "bt1058/bt_speaker_job.hpp"
#include "bt1058/bt_speaker_types.hpp"

namespace bt1058 {

/// One order given to the board, to take its end.
enum class BtJobId : std::uint32_t {};

/// What a submit() answers: the order's number, or Busy.
using BtJobReceipt = std::expected<BtJobId, BtJobFailure>;

/// Who asks: the user precedes the radio by itself.
enum class BtJobOrigin { User, Auto };

/// Whether the user asked to stay disconnected.
enum class UserStop { None, Asked };

/// What is being done, as the status of the module tells it.
enum class BtJobActivity { None, Scan, Connect };

/// The orders, under a short lock: one of the user at a time, which takes
/// back one the radio gave by itself. The askers never wait for the module:
/// they submit, then collect.
// uses-cert: stamp GOLD D1F5-23A1-541D-A84B
class BtJobBoard {
public:
    /// Leaves the order for the task of the module, or Busy. A disconnection
    /// of the user sets userStop(), a connection of the user clears it.
    void submit(const BtOrder& order, BtJobOrigin origin,
                BtJobReceipt& receipt);

    /// The end of the order, once it has one.
    [[nodiscard]] std::optional<BtJobReport> collect(BtJobId id) const;

    /// Takes the order back: it ends as soon as the module allows.
    void cancel(BtJobId id);

    /// For the task of the module: keeps the end of the order that has one
    /// and starts the waiting one.
    void exchange(BtSpeakerJob& job);

    /// Whether the user asked to stay disconnected.
    [[nodiscard]] UserStop userStop() const;

    /// Forgets the userStop(), as a new power-up does.
    void rearm();

    /// The order waiting or running, as the status shows it.
    [[nodiscard]] BtJobActivity activity() const;

private:
    /// An order not yet ended.
    // uses-cert: stamp GOLD 621D-3D5B-FE41-0D54
    struct Ticket {
        BtJobId id;
        BtJobOrigin origin;
        BtOrder order;
    };

    /// An order that ended.
    // uses-cert: stamp GOLD 5ADB-24BE-40DF-0333
    struct Done {
        BtJobId id;
        BtJobReport report;
    };

    [[nodiscard]] bool refuses(BtJobOrigin origin) const;
    void queue(const BtOrder& order, BtJobOrigin origin);
    void settle(const Ticket& ticket, const BtJobReport& report);
    void harvest(BtSpeakerJob& job);
    void startPending(BtSpeakerJob& job);

    mutable std::mutex lock_;
    std::optional<Ticket> pending_;
    std::optional<Ticket> running_;
    /// The last end of each origin.
    std::array<std::optional<Done>, 2> done_;
    std::uint32_t lastId_ = 0;
    UserStop userStop_ = UserStop::None;
    std::optional<BtJobId> cancel_;
};

}  // namespace bt1058
