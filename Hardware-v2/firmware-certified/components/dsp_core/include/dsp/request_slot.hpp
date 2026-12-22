// uses-cert: stamp-file GOLD DF61-4BCF-34D2-6660
/// @file
/// Hand over of one request and its answer between two tasks.
#pragma once

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>

namespace dsp {

/// Why the slot gave no answer.
enum class SlotError : std::uint8_t { Busy, Timeout };

/// Room for one request. Any task posts and waits; only the serving task
/// takes and answers.
// uses-cert: stamp GOLD 741F-E68D-57D8-1DAD
template <typename Request, typename Answer>
class RequestSlot {
public:
    /// Name of one posted request; it is never given twice.
    enum class Ticket : std::uint64_t {};

    /// A request the serving task has to carry out.
    // uses-cert: stamp GOLD BB83-5A3E-4D6C-816F
    struct Pending {
        /// What answer() is told.
        Ticket ticket;
        /// What to do.
        Request request;
    };

    /// Leaves a request and returns at once; the caller must then await
    /// it. Busy while another one is not collected.
    // uses-cert: stamp GOLD 4980-9BF2-0E59-7723
    [[nodiscard]] std::expected<Ticket, SlotError> post(const Request& asked)
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        Cell* cell = at(Stage::Free);
        if (cell == nullptr) {
            return std::unexpected(SlotError::Busy);
        }
        const Ticket ticket{static_cast<std::uint64_t>(cell->ticket) + 1};
        *cell = Cell{Stage::Posted, ticket, asked, std::nullopt};
        return ticket;
    }

    /// Waits for the answer and collects it. On Timeout the request is
    /// dropped: a late answer of it is ignored.
    // uses-cert: stamp GOLD 14A6-FD22-B422-B809
    [[nodiscard]] std::expected<Answer, SlotError> await(
        Ticket ticket, std::chrono::milliseconds timeout)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        answered_.wait_for(lock, timeout, [this, ticket] {
            return cell_.ticket == ticket && cell_.stage == Stage::Answered;
        });
        return collect(ticket);
    }

    /// post() and await() in one.
    // uses-cert: stamp GOLD 77F8-5225-2F4B-2E7C
    [[nodiscard]] std::expected<Answer, SlotError> submit(
        const Request& asked, std::chrono::milliseconds timeout)
    {
        return post(asked).and_then([this, timeout](Ticket ticket) {
            return await(ticket, timeout);
        });
    }

    /// The request not yet taken, if any.
    // uses-cert: stamp GOLD FB6F-737E-2702-DD1A
    [[nodiscard]] std::optional<Pending> take()
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        Cell* cell = at(Stage::Posted);
        if (cell == nullptr) {
            return std::nullopt;
        }
        cell->stage = Stage::Taken;
        return Pending{cell->ticket, *cell->request};
    }

    /// Answers a taken request; ignored when its caller has given up.
    // uses-cert: stamp GOLD 7394-CBC5-5450-9A28
    void answer(Ticket ticket, const Answer& outcome)
    {
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            Cell* cell = at(Stage::Taken);
            if (cell == nullptr || cell->ticket != ticket) {
                return;
            }
            cell->answer = outcome;
            cell->stage = Stage::Answered;
        }
        answered_.notify_all();
    }

private:
    /// Where the request stands.
    enum class Stage : std::uint8_t { Free, Posted, Taken, Answered };

    /// The request and its answer.
    // uses-cert: stamp GOLD 777D-8CCE-5D6B-558C
    struct Cell {
        /// Where the request stands.
        Stage stage = Stage::Free;
        /// Ticket of the last request held, kept when free.
        Ticket ticket{};
        /// The request held.
        std::optional<Request> request;
        /// Its answer, once Answered.
        std::optional<Answer> answer;
    };

    /// The cell when it is at this stage, or none. The mutex must be held.
    // uses-cert: stamp GOLD 1130-FF1F-A35D-18F7
    [[nodiscard]] Cell* at(Stage stage)
    {
        return cell_.stage == stage ? &cell_ : nullptr;
    }

    /// Frees the cell of this ticket, giving its answer if it has one.
    /// The mutex must be held.
    // uses-cert: stamp GOLD 214E-93A3-1845-6478
    [[nodiscard]] std::expected<Answer, SlotError> collect(Ticket ticket)
    {
        if (cell_.ticket != ticket || cell_.stage == Stage::Free) {
            return std::unexpected(SlotError::Timeout);
        }
        Cell& cell = cell_;
        const std::optional<Answer> outcome = cell.answer;
        cell.stage = Stage::Free;
        if (!outcome) {
            return std::unexpected(SlotError::Timeout);
        }
        return *outcome;
    }

    std::mutex mutex_;
    std::condition_variable answered_;
    Cell cell_{};
};

}  // namespace dsp
