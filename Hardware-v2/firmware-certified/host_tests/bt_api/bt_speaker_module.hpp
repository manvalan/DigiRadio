// uses-cert: stamp-file GOLD 7C8C-2704-6AE0-F5F9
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
// uses-cert: stamp GOLD 70E2-0718-0838-A488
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
// uses-cert: stamp GOLD CE42-9F28-6921-0896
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

    /// One tick of the task of the module, with the module answering.
    // uses-cert: stamp GOLD 174E-52AC-171C-500B
    void turn()
    {
        const std::size_t before = board_.log.written.size();
        step();
        nowPublished.store(nowMs_);
        if (board_.log.written.size() > before) {
            bt1058_test::Replies replies;
            module.take(board_.log.written.back(), replies);
            for (const std::string& reply : replies) {
                board_.log.incoming += reply + "\r\n";
            }
        }
    }

    /// That many ticks.
    // uses-cert: stamp GOLD 3D2D-07C1-02F7-FD08
    void run(std::uint32_t turns)
    {
        for (std::uint32_t done = 0; done < turns; ++done) {
            turn();
        }
    }

    // uses-cert: stamp GOLD 97B9-9F3F-B54F-0E26
    void TestBody() override {}

    /// Lines written that are this one.
    // uses-cert: stamp GOLD BCCA-E645-B294-A247
    auto written(std::string_view line) const { return count(line); }

    /// The supply, to switch it off.
    // uses-cert: stamp GOLD 6FE8-C904-EE3E-58BF
    bt1058_test::FakeAnalog& analog() { return board_.analog; }

    // uses-cert: stamp GOLD 55A3-025A-37D5-3F9E
    bt1058::BtJobBoard& jobs() { return jobs_; }
    // uses-cert: stamp GOLD CD8B-7EE5-D8C0-742C
    boot::BtStatusCell& cell() { return board_.cell; }
    // uses-cert: stamp GOLD EF93-FDBB-D69A-ACCD
    bt1058::BtLinkStateCell& link() { return board_.link; }
    // uses-cert: stamp GOLD FE4A-7623-88F1-7AC1
    bt1058::BtPairRequestCell& pairRequest() { return board_.pairRequest; }

    SpeakerModule module;
    /// The time of the last tick, readable from another task.
    std::atomic<std::uint32_t> nowPublished{0};
};

}  // namespace bt_api_test
