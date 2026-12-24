// uses-cert: stamp-file GOLD 1512-569A-4D2C-D9B4
/// @file
/// Host tests of the DAB service list read through the tuner.

#include <algorithm>

#include <gtest/gtest.h>

#include "dab_events_test_constants.hpp"
#include "dab_test_constants.hpp"
#include "dab_tuner_rig.hpp"

namespace {

using radio_test::DabRig;

/// The whole reply of GET_DIGITAL_SERVICE_LIST with two services.
// uses-cert: stamp GOLD 9D22-F7B5-974A-F239
radio_test::Bytes twoServicesReply()
{
    radio_test::Bytes reply = radio_test::bytesOf(radio_test::kReplyHead);
    reply.insert(reply.end(), radio_test::kTwoServices.begin(),
                 radio_test::kTwoServices.end());
    return reply;
}

/// Replies: command taken, then the list, read twice.
// uses-cert: stamp GOLD DC08-6A25-7424-D054
void scriptList(radio_test::FakeRadioSpi& spi)
{
    spi.addReply(radio_test::kStcPending);
    spi.addReply(twoServicesReply());
}

/// Bytes asked by each read, oldest first.
// uses-cert: stamp GOLD 31D6-65AE-F042-693F
std::vector<std::size_t> readSizes(const radio_test::FakeRadioSpi& spi)
{
    std::vector<std::size_t> sizes;
    for (const radio_test::Transfer& each : spi.transfers()) {
        if (each.wanted != 0) {
            sizes.push_back(each.wanted);
        }
    }
    return sizes;
}

/// The load fails with BadReply after reading only SIZE.
// uses-cert: stamp GOLD 4FFD-57D9-E176-7855
void expectBadSize(std::span<const std::uint8_t> head)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(head);
    const auto result = rig.tuner.loadServiceList();
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::BadReply);
    EXPECT_EQ(readSizes(rig.chip.spi).size(), 2);
    EXPECT_FALSE(rig.tuner.serviceList().has_value());
}

}  // namespace

/// One command, SIZE first, then SIZE and the bytes it counts.
// uses-cert: stamp GOLD FB79-6FC2-90A9-41FE
TEST(DabTunerList, ReadsSizeThenTheWholeList)
{
    DabRig rig;
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.loadServiceList().has_value());
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kServiceListBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
    const std::vector<std::size_t> reads = {
        radio_test::kStcPending.size(), radio_test::kSizeReadBytes,
        twoServicesReply().size()};
    EXPECT_EQ(readSizes(rig.chip.spi), reads);
}

/// serviceList() answers a copy of what was read.
// uses-cert: stamp GOLD AB7B-8E51-6B59-672A
TEST(DabTunerList, KeepsTheServices)
{
    DabRig rig;
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.loadServiceList().has_value());
    const auto list = rig.tuner.serviceList();
    ASSERT_TRUE(list.has_value());
    ASSERT_EQ(list->services().size(), 2);
    EXPECT_EQ(list->services()[0].name(), radio_test::kFirstLabel);
    EXPECT_EQ(list->services()[1].serviceId, radio_test::kSecondServiceId);
}

/// A list the buffer cannot hold is not read.
// uses-cert: stamp GOLD A498-5EEF-0945-5EA1
TEST(DabTunerList, ListLargerThanTheBufferIsBadReply)
{
    expectBadSize(radio_test::kHugeListHead);
}

/// Neither is a SIZE that cannot hold the list header.
// uses-cert: stamp GOLD 0E55-980F-F113-417D
TEST(DabTunerList, ListSmallerThanItsHeaderIsBadReply)
{
    expectBadSize(radio_test::kTinyListHead);
}

/// A failed load drops the list of before.
// uses-cert: stamp GOLD 3409-2322-3893-F7A0
TEST(DabTunerList, FailedLoadDropsTheOldList)
{
    DabRig rig;
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.loadServiceList().has_value());
    rig.chip.spi.breakBus();
    ASSERT_FALSE(rig.tuner.loadServiceList().has_value());
    EXPECT_FALSE(rig.tuner.serviceList().has_value());
}

/// The services belong to the ensemble: a new tune drops them.
// uses-cert: stamp GOLD 34CF-D3A3-B429-44E3
TEST(DabTunerList, TuneDropsTheList)
{
    DabRig rig;
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.loadServiceList().has_value());
    rig.chip.spi.breakBus();
    ASSERT_FALSE(
        rig.tuner.tune(*radio::DabChannel::fromIndex(0)).has_value());
    EXPECT_FALSE(rig.tuner.serviceList().has_value());
}

/// The chip tells of a list once: a read that fails is owed and made at
/// the next refresh, though the chip tells of nothing new.
// uses-cert: stamp GOLD DAF6-7FEE-01BF-383E
TEST(DabTunerList, AToldListThatFailsIsReadAtTheNextRefresh)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventServiceList);
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kTinyListHead);
    ASSERT_FALSE(rig.tuner.refreshServiceList().has_value());
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventNone);
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.refreshServiceList().has_value());
    const auto list = rig.tuner.serviceList();
    ASSERT_TRUE(list.has_value());
    EXPECT_EQ(list->services().size(), 2);
}

/// Once read, the list is not read again until the chip tells of another.
// uses-cert: stamp GOLD 5DF8-1273-0A0E-AA83
TEST(DabTunerList, AListReadIsNotReadAgainWithoutNews)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventServiceList);
    scriptList(rig.chip.spi);
    ASSERT_TRUE(rig.tuner.refreshServiceList().has_value());
    const std::size_t written = rig.chip.writes().size();
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventNone);
    ASSERT_TRUE(rig.tuner.refreshServiceList().has_value());
    EXPECT_EQ(rig.chip.writes().size(), written + 1);
}

/// A new tune forgets a list owed by the ensemble of before.
// uses-cert: stamp GOLD EA4E-61D4-61F1-3FB1
TEST(DabTunerList, ATuneForgetsTheOwedList)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventServiceList);
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kTinyListHead);
    ASSERT_FALSE(rig.tuner.refreshServiceList().has_value());
    rig.chip.spi.addReply(radio_test::kStcPending, 2);
    ASSERT_TRUE(
        rig.tuner.beginTune(*radio::DabChannel::fromIndex(0)).has_value());
    const std::size_t written = rig.chip.writes().size();
    rig.chip.spi.addReply(radio_test::kStcPending);
    rig.chip.spi.addReply(radio_test::kEventNone);
    ASSERT_TRUE(rig.tuner.refreshServiceList().has_value());
    EXPECT_EQ(rig.chip.writes().size(), written + 1);
}

/// A chip that has not booted DAB is not touched.
// uses-cert: stamp GOLD A0E6-702B-D140-2139
TEST(DabTunerList, WrongStateUsesNoBus)
{
    DabRig off{radio::BootState{}};
    DabRig fm{radio::BootState::booted(radio::Band::Fm)};
    const auto notBooted = off.tuner.loadServiceList();
    const auto wrongBand = fm.tuner.loadServiceList();
    ASSERT_FALSE(notBooted.has_value());
    ASSERT_FALSE(wrongBand.has_value());
    EXPECT_EQ(notBooted.error(), radio::RadioError::NotBooted);
    EXPECT_EQ(wrongBand.error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(off.chip.spi.transfers().empty());
    EXPECT_TRUE(fm.chip.spi.transfers().empty());
}

/// START and STOP name the service and the component.
// uses-cert: stamp GOLD 6A48-8083-EE01-A36E
TEST(DabTunerService, StartAndStopSendTheCommands)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kStcPending);
    const radio::DabServiceRef service{radio_test::kServiceId,
                                       radio_test::kComponentId};
    ASSERT_TRUE(
        rig.tuner.sendService(radio::startDigitalService(service)));
    ASSERT_TRUE(
        rig.tuner.sendService(radio::stopDigitalService(service)));
    const std::vector<radio_test::Bytes> expected = {
        radio_test::bytesOf(radio_test::kStartBytes),
        radio_test::bytesOf(radio_test::kStopBytes)};
    EXPECT_EQ(rig.chip.writes(), expected);
}

/// The chip can refuse a service.
// uses-cert: stamp GOLD 874E-323F-107B-33FD
TEST(DabTunerService, RefusedStartIsCommandRejected)
{
    DabRig rig;
    rig.chip.spi.addReply(radio_test::kRefused);
    const auto result = rig.tuner.sendService(radio::startDigitalService({}));
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::CommandRejected);
}

/// Neither command reaches a chip that does not run DAB.
// uses-cert: stamp GOLD A34F-82C9-02E5-609C
TEST(DabTunerService, WrongStateUsesNoBus)
{
    DabRig off{radio::BootState{}};
    DabRig fm{radio::BootState::booted(radio::Band::Fm)};
    const auto notBooted =
        off.tuner.sendService(radio::startDigitalService({}));
    const auto wrongBand =
        fm.tuner.sendService(radio::stopDigitalService({}));
    ASSERT_FALSE(notBooted.has_value());
    ASSERT_FALSE(wrongBand.has_value());
    EXPECT_EQ(notBooted.error(), radio::RadioError::NotBooted);
    EXPECT_EQ(wrongBand.error(), radio::RadioError::WrongBand);
    EXPECT_TRUE(off.chip.spi.transfers().empty());
    EXPECT_TRUE(fm.chip.spi.transfers().empty());
}
