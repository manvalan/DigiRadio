// uses-cert: stamp-file GOLD 2282-30AF-7703-2594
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
// uses-cert: stamp GOLD 9C07-FDAE-1E9B-3163
inline ModelSettings rightSettings() { return {"1", "3", "35"}; }

/// Settings with a wrong role.
// uses-cert: stamp GOLD C094-0AFF-CC96-CB45
inline ModelSettings wrongSettings() { return {"0", "3", "35"}; }

/// What PROFILE reads on a source: measured on board 3, 22/12 21:01 UTC.
// uses-cert: stamp GOLD EF0F-EF53-ED97-5439
inline std::string sourceProfile() { return "339"; }

/// The commands of the role a firmware accepts.
enum class Roles { Modcfg, Profile, Neither };

/// What tells one firmware of the module from another.
// uses-cert: stamp GOLD 3CC9-0EA1-107E-BE97
struct Firmware {
    /// Version on the +VER line; none is answered when empty.
    std::string version;
    /// The role commands it accepts.
    Roles roles = Roles::Modcfg;
    /// Value of PROFILE, at first as a receiver.
    std::string profile = "171";
};

/// The firmware of the first board.
// uses-cert: stamp GOLD F043-83EF-06FE-B19D
inline Firmware v210() { return {"V2.1.0"}; }

/// The firmware that answers ERROR to MODCFG.
// uses-cert: stamp GOLD 8FCD-89E1-3E45-838E
inline Firmware v212()
{
    return {"V2.1.2,20260923", Roles::Profile};
}

/// A version never seen.
// uses-cert: stamp GOLD BC78-5019-E205-254A
inline Firmware v900(Roles roles) { return {"V9.0.0", roles}; }

/// The lines the module answers with.
using Replies = std::vector<std::string>;

/// Answers gets with the value and OK, everything else with OK.
// uses-cert: stamp GOLD B4C9-F431-3D39-6617
class ModuleModel {
public:
    /// Starts with the settings of the factory.
    // uses-cert: stamp GOLD E886-7B33-4D3B-0DF7
    explicit ModuleModel(ModelSettings factory = rightSettings(),
                         Memory memory = Memory::Keeps,
                         Firmware firmware = v210())
        : factory_(factory), current_(factory), memory_(memory),
          firmware_(std::move(firmware)), profile_(firmware_.profile)
    {
    }

    /// Value of PROFILE as the module holds it.
    // uses-cert: stamp GOLD 2D91-E56A-EFC5-E5D4
    std::string profile() const { return profile_; }

    /// Takes one written line and adds the answer to the replies.
    // uses-cert: stamp GOLD 6ED8-CF92-53E7-3887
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
    // uses-cert: stamp GOLD FE12-330F-14D9-0A33
    std::string versionLine() const
    {
        return "+VER=FSC-BT1058," + firmware_.version;
    }

    // What the V2.1.2 of board 3 says by itself when it is back.
    // uses-cert: stamp GOLD E47B-F232-CCC5-C5AF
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

    // uses-cert: stamp GOLD E9F8-92CE-FEE7-C0B0
    bool refuses(std::string_view line) const
    {
        const bool mode = line.starts_with("AT+MODCFG");
        const bool profile = line.starts_with("AT+PROFILE");
        return (mode && firmware_.roles != Roles::Modcfg) ||
               (profile && firmware_.roles != Roles::Profile);
    }

    // uses-cert: stamp GOLD B4E0-2746-B41E-FD25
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

    // uses-cert: stamp GOLD 0F0B-CA9C-9E99-A4A0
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

    // uses-cert: stamp GOLD 9557-FCC3-8524-1F44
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
