// uses-cert: stamp-file GOLD 94BD-E543-A4C5-956B
/// @file
/// A fake BT1058 that behaves as the one of board 3 with speakers, and a
/// radio with its service over it. Addresses are invented.
#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <string_view>

#include "bt_service_rig.hpp"

namespace bt_api_test {

/// Whether the speaker of the fake module takes the connection.
enum class Speaker { Takes, Silent };

/// The lines of the module, as measured on V2.1.0 and V2.1.2: the settings
/// come from the model of the firmware tests.
// uses-cert: stamp GOLD 3914-FB6B-2840-B720
class SpeakerModule {
public:
    /// The module with this firmware.
    // uses-cert: stamp GOLD 9AB9-5FCD-D5E1-AE35
    explicit SpeakerModule(bt1058_test::Firmware firmware)
        : settings_(bt1058_test::rightSettings(),
                    bt1058_test::Memory::Keeps, std::move(firmware))
    {
    }

    /// Takes one written line and adds what the module says.
    // uses-cert: stamp GOLD 52D3-45E6-9268-35AE
    void take(std::string_view line, bt1058_test::Replies& replies)
    {
        if (line.starts_with("AT+SCAN=1")) {
            search(replies);
        } else if (line.starts_with("AT+A2DP") || line == "AT+DSCA\r\n") {
            audio(line, replies);
        } else if (line.starts_with("AT+PLIST")) {
            pairings(line, replies);
        } else if (line == "AT+SCAN=0\r\n") {
            replies.emplace_back("OK");
        } else {
            settings_.take(line, replies);
        }
    }

    /// The module plays to a speaker already (+A2DPSTAT=5).
    // uses-cert: stamp GOLD 5953-C6BD-1FB0-6D19
    void playsAlready() { state_ = "5"; }

    /// The power was cut: no connection is left.
    // uses-cert: stamp GOLD BE2B-B3E3-AEB8-077D
    void powerCut() { state_ = "1"; }

    /// Whether a speaker answers the connection.
    Speaker speaker = Speaker::Takes;

    /// The address paired, empty when none.
    std::string paired;

private:
    // uses-cert: stamp GOLD 7AEF-26C4-CC5F-26F5
    static void search(bt1058_test::Replies& replies)
    {
        for (const char* reply :
             {"+DEVSTAT=15", "OK",
              "+SCAN=1,2,08F000000001,-57,16,EDIFIER R1280DBs",
              "+SCAN=2,2,A09A00000002,-52,26,MacBook Air di Michele (2)",
              "+SCAN=E", "+DEVSTAT=7"}) {
            replies.emplace_back(reply);
        }
    }

    // uses-cert: stamp GOLD 46AF-3472-C5B0-72BC
    void connect(std::string_view line, bt1058_test::Replies& replies)
    {
        constexpr std::string_view kPrefix = "AT+A2DPCONN=";
        const std::string mac(line.substr(
            kPrefix.size(), line.find('\r') - kPrefix.size()));
        replies.emplace_back("+A2DPSTAT=2");
        replies.emplace_back("OK");
        state_ = "2";
        if (speaker == Speaker::Takes) {
            replies.emplace_back("+PAIRREQ=957407," + mac);
            replies.emplace_back("+PAIRED=" + mac);
            replies.emplace_back("+A2DPSTAT=3");
            state_ = "3";
            paired = mac;
        }
    }

    // uses-cert: stamp GOLD 1D07-0826-9EF5-043C
    void stream(bt1058_test::Replies& replies)
    {
        for (const char* reply :
             {"+ABSVOL=127", "ERROR", "+A2DPSTAT=4", "+A2DPSR=48000",
              "+A2DPENC=1", "+A2DPSTAT=5"}) {
            replies.emplace_back(reply);
        }
        state_ = "5";
    }

    // uses-cert: stamp GOLD 897F-16E7-2726-BEB9
    void audio(std::string_view line, bt1058_test::Replies& replies)
    {
        if (line.starts_with("AT+A2DPCONN=")) {
            connect(line, replies);
        } else if (line == "AT+A2DPAUDIO=1\r\n") {
            stream(replies);
        } else if (line == "AT+A2DPSTAT\r\n") {
            replies.emplace_back("+A2DPSTAT=" + state_);
            replies.emplace_back("OK");
        } else {
            state_ = "1";
            replies.emplace_back("OK");
            replies.emplace_back("+A2DPSTAT=1");
        }
    }

    // V2.1.2 says OK to the removal by address and keeps the pairing.
    // uses-cert: stamp GOLD 0F83-5862-5EA9-31A9
    void pairings(std::string_view line, bt1058_test::Replies& replies)
    {
        if (line == "AT+PLIST\r\n") {
            if (!paired.empty()) {
                replies.emplace_back("+PLIST=1,320," + paired + ",Box");
            }
            replies.emplace_back("+PLIST=E");
        } else if (line == "AT+PLIST=1\r\n") {
            paired.clear();
        }
        replies.emplace_back("OK");
    }

    bt1058_test::ModuleModel settings_;
    std::string state_ = "1";
};

/// The radio: the service over the fake UART and the module.
// uses-cert: stamp GOLD A64D-A3C8-85AB-CB5E
class Radio : public bt1058_test::ServiceFixture {
public:
    /// Powers up and brings the module to Ready.
    // uses-cert: stamp GOLD 6AF9-ED7E-1CBC-FA12
    explicit Radio(bt1058_test::Firmware firmware) : module(firmware)
    {
        reachWaiting();
        board_.log.incoming = "+VER=1\r\n";
        run(bt1058_test::kSettleSteps);
    }

    /// One period of the task with this body, the module answering.
    // uses-cert: stamp GOLD 8E11-E08F-0C4C-7819
    void turn(core::IPeriodic& body)
    {
        const std::size_t before = board_.log.written.size();
        nowMs_ += bt1058_test::kStepMs;
        body.tick(bt1058_test::at(nowMs_));
        nowPublished.store(nowMs_);
        if (board_.log.written.size() > before) {
            bt1058_test::Replies replies;
            module.take(board_.log.written.back(), replies);
            for (const std::string& reply : replies) {
                say(reply);
            }
        }
    }

    /// One period with the service alone.
    // uses-cert: stamp GOLD BCFB-D3FD-6BD4-3BED
    void turn() { turn(service_); }

    /// Puts a line of the module on the UART.
    // uses-cert: stamp GOLD 599C-C4F0-0A0A-47FD
    void say(std::string_view line)
    {
        board_.log.incoming += std::string(line) + "\r\n";
    }

    /// The service of the module.
    // uses-cert: stamp GOLD 73DB-9446-02BD-D056
    bt1058::Bt1058Service& service() { return service_; }

    /// That many ticks.
    // uses-cert: stamp GOLD 3D2D-07C1-02F7-FD08
    void run(std::uint32_t turns)
    {
        for (std::uint32_t done = 0; done < turns; ++done) {
            turn();
        }
    }

    /// Not a test by itself.
    // uses-cert: stamp GOLD 97B9-9F3F-B54F-0E26
    void TestBody() override {}

    /// Lines written that are this one.
    // uses-cert: stamp GOLD BCCA-E645-B294-A247
    auto written(std::string_view line) const { return count(line); }

    /// The fakes: supply, status, cells.
    // uses-cert: stamp GOLD AB7D-6B73-6554-5CBF
    auto& board() { return board_; }

    /// Where the orders are left.
    // uses-cert: stamp GOLD 55A3-025A-37D5-3F9E
    bt1058::BtJobBoard& jobs() { return jobs_; }

    SpeakerModule module;
    /// The time of the last tick, readable from another task.
    std::atomic<std::uint32_t> nowPublished{0};
};

}  // namespace bt_api_test
