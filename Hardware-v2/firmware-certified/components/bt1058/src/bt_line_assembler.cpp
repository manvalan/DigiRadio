// uses-cert: stamp-file GOLD FD1A-BF5B-9833-B4F9
/// @file
/// Cutting of the BT1058 UART bytes into lines.

#include "bt1058/bt_line_assembler.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <utility>

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

namespace {

// uses-cert: stamp GOLD 6EF0-E7E7-5A56-0E78
bool isLineEnd(std::uint8_t byte) noexcept
{
    return byte == '\r' || byte == '\n';
}

}  // namespace

// uses-cert: stamp GOLD 4E55-D0B9-5194-9E63
void BtLineAssembler::feed(std::span<const std::uint8_t> bytes)
{
    for (const std::uint8_t byte : bytes) {
        addByte(byte);
    }
}

// uses-cert: stamp GOLD 3A4B-AB17-1B2C-BDC9
bool BtLineAssembler::hasLine() const noexcept { return !ready_.empty(); }

// uses-cert: stamp GOLD 1227-BC38-B6A7-412F
void BtLineAssembler::next()
{
    if (ready_.empty()) {
        return;
    }
    current_ = std::move(ready_.front());
    ready_.pop_front();
}

// uses-cert: stamp GOLD 1F61-1670-ADAF-1CBB
std::string_view BtLineAssembler::current() const noexcept { return current_; }

// uses-cert: stamp GOLD F71A-BD1B-EA28-D244
std::size_t BtLineAssembler::dropped() const noexcept { return dropped_; }

// uses-cert: stamp GOLD 4ADF-4364-30C0-3AF8
void BtLineAssembler::addByte(std::uint8_t byte)
{
    if (isLineEnd(byte)) {
        endLine();
    } else if (byte == 0 || discarding_) {
        return;
    } else if (partial_.size() == kBtLineMaxBytes) {
        partial_.clear();
        discarding_ = true;
        ++dropped_;
    } else {
        partial_.push_back(static_cast<char>(byte));
    }
}

// uses-cert: stamp GOLD F272-9C61-972D-8902
void BtLineAssembler::endLine()
{
    const bool keep = !discarding_ && !partial_.empty();
    discarding_ = false;
    if (!keep) {
        return;
    }
    if (ready_.size() == kBtPendingLinesMax) {
        ++dropped_;
    } else {
        ready_.push_back(std::move(partial_));
    }
    partial_.clear();
}

}  // namespace bt1058
