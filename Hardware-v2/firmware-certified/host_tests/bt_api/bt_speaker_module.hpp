// uses-cert: stamp-file GOLD E3D6-6E98-26C4-7807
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
// uses-cert: stamp GOLD 917A-E9E3-849D-4268
class SpeakerModule {
public:
    /// The module with this firmware.
    // uses-cert: stamp GOLD E738-5948-4179-7920
    explicit SpeakerModule(bt1058_test::Firmware firmware)
        : settings_(bt1058_test::rightSettings(),
                    bt1058_test::Memory::Keeps, std::move(firmware))
    {
    }

    /// Takes one written line and adds what the module says.
    // uses-cert: stamp GOLD 37BF-8751-2748-E296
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
    // uses-cert: stamp GOLD DB93-0786-468A-8CF8
    void playsAlready() { state_ = "5"; }

    /// The power was cut: no connection is left.
    // uses-cert: stamp GOLD CD58-6F9C-CFC4-D8AA
    void powerCut() { state_ = "1"; }

    /// Whether a speaker answers the connection.
    Speaker speaker = Speaker::Takes;

    /// The address paired, empty when none.
    std::string paired;

private:
    // uses-cert: stamp GOLD 4D41-6131-F094-B189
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

    // uses-cert: stamp GOLD 8BCD-0FA4-6128-E002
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

    // uses-cert: stamp GOLD BB03-FC9B-200E-BF44
    void stream(bt1058_test::Replies& replies)
    {
        for (const char* reply :
             {"+ABSVOL=127", "ERROR", "+A2DPSTAT=4", "+A2DPSR=48000",
              "+A2DPENC=1", "+A2DPSTAT=5"}) {
            replies.emplace_back(reply);
        }
        state_ = "5";
    }

    // uses-cert: stamp GOLD 2AB5-6B05-F3B3-E098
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
    // uses-cert: stamp GOLD ADF2-8324-EC38-95B7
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
// uses-cert: stamp GOLD 4CFE-EAF1-7EFC-9911
class Radio : public bt1058_test::ServiceFixture {
public:
    /// Powers up and brings the module to Ready.
    // uses-cert: stamp GOLD 67C8-FECD-191E-01D5
    explicit Radio(bt1058_test::Firmware firmware) : module(firmware)
    {
        reachWaiting();
        board_.log.incoming = "+VER=1\r\n";
        run(bt1058_test::kSettleSteps);
    }

    /// One period of the task with this body, the module answering.
    // uses-cert: stamp GOLD A792-4DD0-78A5-92B3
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
    // uses-cert: stamp GOLD 4A28-90C3-BB18-9B7C
    void turn() { turn(service_); }

    /// Puts a line of the module on the UART.
    // uses-cert: stamp GOLD E32F-1E31-9C01-AD10
    void say(std::string_view line)
    {
        board_.log.incoming += std::string(line) + "\r\n";
    }

    /// The service of the module.
    // uses-cert: stamp GOLD D85C-41C9-99CD-A062
    bt1058::Bt1058Service& service() { return service_; }

    /// That many ticks.
    // uses-cert: stamp GOLD 2105-975C-5CC8-51D6
    void run(std::uint32_t turns)
    {
        for (std::uint32_t done = 0; done < turns; ++done) {
            turn();
        }
    }

    /// Not a test by itself.
    // uses-cert: stamp GOLD 7FDB-A408-A393-FB3A
    void TestBody() override {}

    /// Lines written that are this one.
    // uses-cert: stamp GOLD 8E0A-51D9-38DA-6E2E
    auto written(std::string_view line) const { return count(line); }

    /// The fakes: supply, status, cells.
    // uses-cert: stamp GOLD 7167-B01E-CD37-57A1
    auto& board() { return board_; }

    /// Where the orders are left.
    // uses-cert: stamp GOLD CE8F-13BC-B288-9412
    bt1058::BtJobBoard& jobs() { return jobs_; }

    SpeakerModule module;
    /// The time of the last tick, readable from another task.
    std::atomic<std::uint32_t> nowPublished{0};
};

}  // namespace bt_api_test
