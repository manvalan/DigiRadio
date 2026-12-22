// uses-cert: stamp-file GOLD B43F-A60C-CAF8-F8D4
/// @file
/// A model of the settings of the BT1058 that answers the AT lines.
#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace bt1058_test {

/// The three settings, in the order MODCFG, AUXCFG, I2SCFG.
using ModelSettings = std::array<std::string, std::size_t{2} + 1>;

/// Whether the model keeps its settings across AT+REBOOT.
enum class Memory { Keeps, Forgets };

/// Settings as the board needs them.
// uses-cert: stamp GOLD 0F8C-F1A5-0919-4F9D
inline ModelSettings rightSettings() { return {"1", "3", "35"}; }

/// Settings with a wrong role.
// uses-cert: stamp GOLD 6D90-B494-4B59-8473
inline ModelSettings wrongSettings() { return {"0", "3", "35"}; }

/// The lines the module answers with.
using Replies = std::vector<std::string>;

/// Answers gets with the value and OK, everything else with OK.
// uses-cert: stamp GOLD EAEC-6DA1-C498-E534
class ModuleModel {
public:
    /// Starts with the settings of the factory.
    // uses-cert: stamp GOLD B62D-2592-8056-A3B8
    explicit ModuleModel(ModelSettings factory = rightSettings(),
                         Memory memory = Memory::Keeps)
        : factory_(factory), current_(factory), memory_(memory)
    {
    }

    /// Takes one written line and adds the answer to the replies.
    // uses-cert: stamp GOLD 6865-9AFA-646F-6720
    void take(std::string_view line, Replies& replies)
    {
        for (std::size_t index = 0; index < current_.size(); ++index) {
            takeSetting(index, line, replies);
        }
        replies.emplace_back("OK");
        if (line == "AT+REBOOT\r\n" && memory_ == Memory::Forgets) {
            current_ = factory_;
        }
    }

private:
    // uses-cert: stamp GOLD D997-1F5D-E391-136C
    void takeSetting(std::size_t index, std::string_view line,
                     Replies& replies)
    {
        const std::string set = "AT+" + keyOf(index) + "=";
        if (line == "AT+" + keyOf(index) + "\r\n") {
            replies.push_back("+" + keyOf(index) + "=" + current_[index]);
        } else if (line.starts_with(set)) {
            current_[index] = line.substr(set.size());
            current_[index].erase(current_[index].find('\r'));
        }
    }

    // uses-cert: stamp GOLD E16D-C612-2029-DAD7
    static std::string keyOf(std::size_t index)
    {
        constexpr auto kKeys =
            std::to_array<std::string_view>({"MODCFG", "AUXCFG", "I2SCFG"});
        return std::string(kKeys[index]);
    }

    ModelSettings factory_;
    ModelSettings current_;
    Memory memory_;
};

}  // namespace bt1058_test
