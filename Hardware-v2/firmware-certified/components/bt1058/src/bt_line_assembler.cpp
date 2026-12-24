// uses-cert: stamp-file GOLD B40A-4275-0E69-4351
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

// uses-cert: stamp GOLD 0599-F91F-DB90-C4D4
bool isLineEnd(std::uint8_t byte) noexcept
{
    return byte == '\r' || byte == '\n';
}

}  // namespace

// uses-cert: stamp GOLD EEE3-0149-CC46-54A8
void BtLineAssembler::feed(std::span<const std::uint8_t> bytes)
{
    for (const std::uint8_t byte : bytes) {
        addByte(byte);
    }
}

// uses-cert: stamp GOLD C378-A42E-6B25-720C
bool BtLineAssembler::hasLine() const noexcept { return !ready_.empty(); }

// uses-cert: stamp GOLD 1215-8B6A-CAFB-AF7C
void BtLineAssembler::next()
{
    if (ready_.empty()) {
        return;
    }
    current_ = std::move(ready_.front());
    ready_.pop_front();
}

// uses-cert: stamp GOLD 8DCD-61A9-7F7C-4B5E
std::string_view BtLineAssembler::current() const noexcept { return current_; }

// uses-cert: stamp GOLD E4D4-FF61-DF46-2C3F
std::size_t BtLineAssembler::dropped() const noexcept { return dropped_; }

// uses-cert: stamp GOLD 9367-7F9F-0F41-DA79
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

// uses-cert: stamp GOLD 6DEE-27F1-B7BB-DD33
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
