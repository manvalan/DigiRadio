// uses-cert: stamp-file GOLD DB6A-14D4-7823-7AF7
/// @file
/// A model of the settings of the BT1058 that answers the AT lines.
#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "bt1058/bt_settings_constants.hpp"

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

/// What PROFILE reads on a source: measured on board 3, 22/12 21:01 UTC.
// uses-cert: stamp GOLD D541-83EF-ADC7-480B
inline std::string sourceProfile() { return "339"; }

/// The commands of the role a firmware accepts.
enum class Roles { Modcfg, Profile, Neither };

/// What tells one firmware of the module from another.
// uses-cert: stamp GOLD E24B-F816-8EAB-615F
struct Firmware {
    /// Version on the +VER line; none is answered when empty.
    std::string version;
    /// The role commands it accepts.
    Roles roles = Roles::Modcfg;
    /// Value of PROFILE, at first as a receiver.
    std::string profile = "171";
};

/// The firmware of the first board.
// uses-cert: stamp GOLD AD04-5946-231A-7A68
inline Firmware v210() { return {"V2.1.0"}; }

/// The firmware that answers ERROR to MODCFG.
// uses-cert: stamp GOLD BB4E-19D4-EAA2-4F8E
inline Firmware v212()
{
    return {"V2.1.2,20260923", Roles::Profile};
}

/// A version never seen.
// uses-cert: stamp GOLD 6445-CBE6-295C-80A3
inline Firmware v900(Roles roles) { return {"V9.0.0", roles}; }

/// The lines the module answers with.
using Replies = std::vector<std::string>;

/// Answers gets with the value and OK, everything else with OK.
// uses-cert: stamp GOLD C939-8E6F-A0BF-0ED9
class ModuleModel {
public:
    /// Starts with the settings of the factory.
    // uses-cert: stamp GOLD 7D53-13B1-C8CB-AAB0
    explicit ModuleModel(ModelSettings factory = rightSettings(),
                         Memory memory = Memory::Keeps,
                         Firmware firmware = v210())
        : factory_(factory), current_(factory), memory_(memory),
          firmware_(std::move(firmware)), profile_(firmware_.profile)
    {
    }

    /// Value of PROFILE as the module holds it.
    // uses-cert: stamp GOLD BA6D-F4F7-9E18-3BC2
    std::string profile() const { return profile_; }

    /// Takes one written line and adds the answer to the replies.
    // uses-cert: stamp GOLD E859-12CC-7CBA-F6B0
    void take(std::string_view line, Replies& replies)
    {
        if (refuses(line)) {
            replies.emplace_back("ERROR");
            return;
        }
        if (line == "AT+VER\r\n" && !firmware_.version.empty()) {
            replies.push_back(versionLine());
        }
        takeProfile(line, replies);
        for (std::size_t index = 0; index < current_.size(); ++index) {
            takeSetting(index, line, replies);
        }
        replies.emplace_back("OK");
        if (line == "AT+REBOOT\r\n") {
            restart(replies);
        }
    }

private:
    // uses-cert: stamp GOLD 34EE-B80F-4E5C-C6FC
    std::string versionLine() const
    {
        return "+VER=FSC-BT1058," + firmware_.version;
    }

    // What the V2.1.2 of board 3 says by itself when it is back.
    // uses-cert: stamp GOLD 05EE-102C-BFD7-D5E5
    void restart(Replies& replies)
    {
        if (memory_ == Memory::Forgets) {
            current_ = factory_;
        }
        if (firmware_.roles == Roles::Profile) {
            const bool source = profile_ == sourceProfile();
            replies.emplace_back(source ? "+DEVMOD:MASTER" : "+DEVMOD:SLAVE");
            replies.push_back(versionLine());
            replies.push_back("+PROFILE=" + profile_);
        }
    }

    // uses-cert: stamp GOLD AFA6-D8CD-8B07-AD0F
    bool refuses(std::string_view line) const
    {
        const bool mode = line.starts_with("AT+MODCFG");
        const bool profile = line.starts_with("AT+PROFILE");
        return (mode && firmware_.roles != Roles::Modcfg) ||
               (profile && firmware_.roles != Roles::Profile);
    }

    // uses-cert: stamp GOLD 7FB4-52CF-6D44-D531
    void takeProfile(std::string_view line, Replies& replies)
    {
        constexpr std::string_view kSet = "AT+PROFILE=";
        if (line == "AT+PROFILE\r\n") {
            replies.push_back("+PROFILE=" + profile_);
        } else if (line.starts_with(kSet) && memory_ == Memory::Keeps) {
            profile_ = line.substr(kSet.size());
            profile_.erase(profile_.find('\r'));
            // V2.1.2 takes 343 and reads it back without one bit.
            profile_ = profile_ == "343" ? sourceProfile() : profile_;
        }
    }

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
    Firmware firmware_;
    std::string profile_;
};

}  // namespace bt1058_test
