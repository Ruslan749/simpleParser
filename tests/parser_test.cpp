#include <gtest/gtest.h>

#include "../include/simple_parser.hpp"
#include <vector>

TEST(InputPacketHeaderTest, GetSetSize) {
    InputPacketHeader header;

    header.setFullSize(100);
    EXPECT_EQ(header.getFullSize(), 100);

    header.setFullSize(65535);
    EXPECT_EQ(header.getFullSize(), 65535);

    header.setFullSize(7);
    EXPECT_EQ(header.getFullSize(), 7);
    }

TEST(InputPacketHeaderTest, SQNBits) {
    InputPacketHeader header;

    header.setSQN(0);
    EXPECT_EQ(header.getSQN(), 0);

    header.setSQN(1);
    EXPECT_EQ(header.getSQN(), 1);

    header.setSQN(2);
    EXPECT_EQ(header.getSQN(), 2);

    header.setSQN(3);
    EXPECT_EQ(header.getSQN(), 3);

    header.setSQN(5);
    EXPECT_EQ(header.getSQN(), 1);

    header.setSQN(255);
    EXPECT_EQ(header.getSQN(), 3);
    }

TEST(PacketTest, PacketWithoutData) {
    SimplePacket packet;

    packet.header.startByte = 0x53;
    packet.header.address = 0x10;
    packet.header.setFullSize(7);
    packet.header.setSQN(2);
    packet.header.commandCode = 0xA0;

    packet.calculateCRC();

    uint8_t expectedCRC = 0x53 ^ 0x10 ^ 0x07 ^ 0x00 ^ 0x02 ^ 0xA0;

    EXPECT_EQ(packet.CRC, expectedCRC);
    EXPECT_TRUE(packet.data.empty());
    EXPECT_TRUE(packet.validate());
    EXPECT_TRUE(packet.verifyCRC());
    }

TEST(PacketTest, PacketWithData) {
    SimplePacket packet;

    packet.header.startByte = 0x53;
    packet.header.address = 0x20;
    packet.header.setFullSize(10);
    packet.header.setSQN(1);
    packet.header.commandCode = 0xB0;

    packet.data = { 0x11, 0x22, 0x33 };

    packet.calculateCRC();

    uint8_t expectedCRC = 0x53 ^ 0x20 ^ 0x0A ^ 0x00 ^ 0x01 ^ 0xB0 ^ 0x11 ^ 0x22 ^ 0x33;
    EXPECT_EQ(packet.CRC, expectedCRC);
    EXPECT_FALSE(packet.data.empty());
    EXPECT_EQ(packet.data.size(), 3);
    EXPECT_TRUE(packet.verifyCRC());
    }

TEST(PacketTest, PacketValidation) {
    SimplePacket packet;

    packet.header.startByte = 0x53;
    packet.header.address = 0x30;
    packet.header.setFullSize(10);
    packet.header.setSQN(2);
    packet.header.commandCode = 0xC0;
    packet.data = { 0x01, 0x02, 0x03 };
    packet.CRC = 0xAA;

    EXPECT_TRUE(packet.validate());

    packet.header.startByte = 0x52;
    EXPECT_FALSE(packet.validate());
    packet.header.startByte = 0x53;

    packet.header.address = 0x80;
    EXPECT_FALSE(packet.validate());
    packet.header.address = 0x30;

    packet.header.SQN = 5;
    EXPECT_TRUE(packet.validate());
    packet.header.setSQN(2);

    packet.header.setFullSize(5);
    EXPECT_FALSE(packet.validate());
    packet.header.setFullSize(10);

    packet.header.setFullSize(8);
    EXPECT_FALSE(packet.validate());
    }

TEST(SimpleParserTest, ParseMinimalPacket) {
    SimpleParser parser;

    uint8_t correctCRC = 0x53 ^ 0x10 ^ 0x07 ^ 0x00 ^ 0x02 ^ 0xA0;

    std::vector<uint8_t> packet = {
        0x53, 0x10, 0x07, 0x00, 0x02, 0xA0, correctCRC
        };

    for (size_t i = 0; i < packet.size(); ++i) {
        parser.push(packet[i]);

        if (i < packet.size() - 1) {
            EXPECT_FALSE(parser.has_packet());
            EXPECT_FALSE(parser.in_error());
            }
        }

    EXPECT_TRUE(parser.has_packet());
    EXPECT_FALSE(parser.in_error());

    auto parsedPacket = parser.get_packet();
    ASSERT_NE(parsedPacket, nullptr);

    EXPECT_EQ(parsedPacket->header.startByte, 0x53);
    EXPECT_EQ(parsedPacket->header.address, 0x10);
    EXPECT_EQ(parsedPacket->header.getFullSize(), 7);
    EXPECT_EQ(parsedPacket->header.getSQN(), 2);
    EXPECT_EQ(parsedPacket->header.commandCode, 0xA0);
    EXPECT_EQ(parsedPacket->CRC, correctCRC);
    EXPECT_TRUE(parsedPacket->data.empty());
    EXPECT_TRUE(parsedPacket->validate());
    EXPECT_TRUE(parsedPacket->verifyCRC());
    }

TEST(SimpleParserTest, ParsePacketWithData) {
    SimpleParser parser;

    std::vector<uint8_t> packet = {
    0x53, 0x20, 0x0A, 0x00, 0x01, 0xB0,
    0x11, 0x22, 0x33,
    0xC8
        };

    for (uint8_t byte : packet) {
        parser.push(byte);
        }

    EXPECT_TRUE(parser.has_packet());
    auto parsedPacket = parser.get_packet();

    ASSERT_NE(parsedPacket, nullptr);
    EXPECT_EQ(parsedPacket->data.size(), 3);
    EXPECT_EQ(parsedPacket->data[0], 0x11);
    EXPECT_EQ(parsedPacket->data[1], 0x22);
    EXPECT_EQ(parsedPacket->data[2], 0x33);
    EXPECT_EQ(parsedPacket->CRC, 0xC8);
    }

TEST(SimpleParserTest, ParseMultiplePackets) {
    SimpleParser parser;
    std::vector<uint8_t> data = {
        0x53, 0x10, 0x07, 0x00, 0x00, 0xA0, 0xE4,  // Пакет 1
        0x53, 0x20, 0x07, 0x00, 0x01, 0xB0, 0xC5   // Пакет 2
        };

    int packetCount = 0;

    for (size_t i = 0; i < data.size(); i++) {
        uint8_t byte = data[i];
        parser.push(byte);
        if (parser.has_packet()) {
            auto packet = parser.get_packet();
            packetCount++;
            if (packetCount == 1) {
                EXPECT_EQ(packet->header.address, 0x10);
                EXPECT_EQ(packet->CRC, 0xE4);
                } else if (packetCount == 2) {
                    EXPECT_EQ(packet->header.address, 0x20);
                    EXPECT_EQ(packet->CRC, 0xC5);
                    }
            }

        if (parser.in_error()) {
            parser.reset();
            }
        }
    EXPECT_EQ(packetCount, 2);
    }

TEST(SimpleParserTest, ErrorHandling) {
    SimpleParser parser;

    parser.push(0x52);
    EXPECT_FALSE(parser.has_packet());
    EXPECT_FALSE(parser.in_error());

    parser.push(0x53);
    parser.push(0x10);
    parser.push(0x05);  // sizeLow = 5 (НЕВЕРНО!)
    parser.push(0x00);
    parser.push(0x02);
    parser.push(0xA0);

    EXPECT_TRUE(parser.in_error());


    parser.reset();
    EXPECT_FALSE(parser.in_error());
    std::vector<uint8_t> goodPacket = {
        0x53, 0x10, 0x07, 0x00, 0x02, 0xA0, 0x00
        };

    uint8_t crc = 0x53 ^ 0x10 ^ 0x07 ^ 0x00 ^ 0x02 ^ 0xA0;
    goodPacket[6] = crc;

    for (uint8_t byte : goodPacket) {
        parser.push(byte);
        }

    EXPECT_TRUE(parser.has_packet());
    EXPECT_FALSE(parser.in_error());
    }

TEST(SimpleParserTest, GarbageBeforePacket) {
    SimpleParser parser;
    uint8_t correctCRC = 0x53 ^ 0x10 ^ 0x07 ^ 0x00 ^ 0x02 ^ 0xA0;

    std::vector<uint8_t> data = {
        0x00, 0xFF, 0xAA, 0x55,
        0x53, 0x10, 0x07, 0x00, 0x02, 0xA0, correctCRC
        };

    for (uint8_t byte : data) {
        parser.push(byte);
        }

    EXPECT_TRUE(parser.has_packet());
    EXPECT_FALSE(parser.in_error());

    auto packet = parser.get_packet();
    EXPECT_EQ(packet->header.startByte, 0x53);
    EXPECT_EQ(packet->header.address, 0x10);
    EXPECT_EQ(packet->CRC, correctCRC);
    }

TEST(SimpleParserTest, ResetFunctionality) {
    SimpleParser parser;

    parser.push(0x53);
    parser.push(0x10);
    parser.push(0x07);


    parser.reset();

    EXPECT_FALSE(parser.has_packet());
    EXPECT_FALSE(parser.in_error());

    uint8_t correctCRC = 0x53 ^ 0x20 ^ 0x07 ^ 0x00 ^ 0x01 ^ 0xB0;

    std::vector<uint8_t> packet = {
        0x53, 0x20, 0x07, 0x00, 0x01, 0xB0, correctCRC
        };

    for (uint8_t byte : packet) {
        parser.push(byte);
        }

    EXPECT_TRUE(parser.has_packet());
    auto parsedPacket = parser.get_packet();
    EXPECT_EQ(parsedPacket->header.address, 0x20);
    EXPECT_EQ(parsedPacket->CRC, correctCRC);
    }

TEST(SimpleParserTest, MaxSizePacket) {
    SimpleParser parser;

    std::vector<uint8_t> packet({ 0x53,0x30,0xFF,0x00,0x03,0xC0 });

    for (int i = 0; i < 248; ++i) {
        packet.push_back(i % 256);
        }

    uint8_t crc = 0;
    for (uint8_t byte : packet) {
        crc ^= byte;
        }
    packet.push_back(crc);

    for (uint8_t byte : packet) {
        parser.push(byte);
        }

    EXPECT_TRUE(parser.has_packet());
    auto parsedPacket = parser.get_packet();

    EXPECT_EQ(parsedPacket->header.getFullSize(), 255);
    EXPECT_EQ(parsedPacket->data.size(), 248);
    EXPECT_TRUE(parsedPacket->verifyCRC());
    }

class SimpleParserFixture : public ::testing::Test {
    protected:
    void SetUp() override {
        parser.reset();
        }

    void TearDown() override {
        parser.reset();
        }

    SimpleParser parser;

    std::vector<uint8_t> createTestPacket(
        uint8_t address,
        uint8_t sqn,
        uint8_t command,
        const std::vector<uint8_t>& data
    ) {
        std::vector<uint8_t> packet;

        packet.push_back(0x53);
        packet.push_back(address);

        uint16_t totalSize = 6 + data.size() + 1;
        packet.push_back(static_cast<uint8_t>(totalSize & 0xFF));
        packet.push_back(static_cast<uint8_t>((totalSize >> 8) & 0xFF));

        packet.push_back(sqn);
        packet.push_back(command);

        packet.insert(packet.end(), data.begin(), data.end());

        uint8_t crc = 0;
        for (uint8_t byte : packet) {
            crc ^= byte;
            }
        packet.push_back(crc);

        return packet;
        }
    };

TEST_F(SimpleParserFixture, ParseWithFixture) {
    auto packetData = createTestPacket(0x40, 0x02, 0xD0, { 0x01, 0x02, 0x03 });

    for (uint8_t byte : packetData) {
        parser.push(byte);
        }

    EXPECT_TRUE(parser.has_packet());
    auto packet = parser.get_packet();

    EXPECT_EQ(packet->header.address, 0x40);
    EXPECT_EQ(packet->header.commandCode, 0xD0);
    EXPECT_EQ(packet->data.size(), 3);
    }

TEST_F(SimpleParserFixture, PartialPacketThenComplete) {
    auto packetData = createTestPacket(0x50, 0x01, 0xE0, { 0xAA, 0xBB });

    for (int i = 0; i < 4; ++i) {
        parser.push(packetData[i]);
        EXPECT_FALSE(parser.has_packet());
        EXPECT_FALSE(parser.in_error());
        }

    for (size_t i = 4; i < packetData.size(); ++i) {
        parser.push(packetData[i]);
        }

    EXPECT_TRUE(parser.has_packet());
    }


int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
    }
