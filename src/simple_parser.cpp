#include "../include/includs.hpp"
#include "../include/simple_parser.hpp"

uint16_t InputPacketHeader::getFullSize() const {
    return static_cast<uint16_t>(sizeLow) |
        (static_cast<uint16_t>(sizeHigh) << 8);
    }

void InputPacketHeader::setFullSize(uint16_t size) {
    sizeLow = static_cast<uint8_t>(size & 0xFF);
    sizeHigh = static_cast<uint8_t>((size >> 8) & 0xFF);
    }

uint8_t InputPacketHeader::getSQN() const {
    return SQN & 0x03;
    }

void InputPacketHeader::setSQN(uint8_t sqn) {
    SQN = sqn & 0x03;
    }

void Packet::calculateCRC() {
    CRC = 0;
    const uint8_t* headerBytes = reinterpret_cast<const uint8_t*>(&header);
    for (size_t i = 0; i < sizeof(InputPacketHeader); ++i) {
        CRC ^= headerBytes[i];
        }
    for (uint8_t byte : data) {
        CRC ^= byte;
        }
    }

bool Packet::verifyCRC() const {
    uint8_t calculatedCRC = 0;
    const uint8_t* headerBytes = reinterpret_cast<const uint8_t*>(&header);
    for (size_t i = 0; i < sizeof(InputPacketHeader); ++i) {
        calculatedCRC ^= headerBytes[i];
        }
    for (uint8_t byte : data) {
        calculatedCRC ^= byte;
        }
    return calculatedCRC == CRC;
    }

bool Packet::validate() const {
    if (header.startByte != 0x53) return false;
    if (header.address > 0x7E) return false;
    if (header.getSQN() > 3) return false;

    uint16_t fullSize = header.getFullSize();
    if (fullSize < sizeof(InputPacketHeader) + 1) return false;
    if (fullSize != sizeof(InputPacketHeader) + data.size() + 1) return false;

    return true;
    }

bool Packet::validateCommand() const {
    return true;
    }

std::string BuzzerPacket::to_string() const {
    std::stringstream result;
    result << "BuzzerPacket {\n";
    result << "  command: 0x6A (BUZ)\n";
    result << "  readerNumber: " << (int)buzData.readerNumber << "\n";
    result << "  tonCode: " << (int)buzData.tonCode << "\n";
    result << "  onTime: " << (int)buzData.onTime << " ms\n";
    result << "  offTime: " << (int)buzData.offTime << " ms\n";
    result << "  count: " << (int)buzData.count << "\n";
    result << "  CRC: 0x" << std::hex << std::setw(2) << std::setfill('0') << (int)CRC;
    result << " (" << (verifyCRC() ? "valid" : "INVALID") << ")\n";
    result << "}";
    return result.str();
    }

bool BuzzerPacket::validateCommand() const {
    return data.size() == sizeof(DataCommandBUZ);
    }

std::string Command60Packet::to_string() const {
    std::stringstream result;
    result << "Command60Packet {\n";
    result << "  command: 0x60\n";
    result << "  data: none (as expected)\n";
    result << "  CRC: 0x" << std::hex << std::setw(2) << std::setfill('0') << (int)CRC;
    result << " (" << (verifyCRC() ? "valid" : "INVALID") << ")\n";
    result << "}";
    return result.str();
    }

bool Command60Packet::validateCommand() const {
    return data.empty();
    }

std::string SimplePacket::to_string() const {
    std::string result = "SimplePacket {\n";
    result += "  startByte: 0x" + to_hex(header.startByte) + "\n";
    result += "  address: 0x" + to_hex(header.address) + "\n";
    result += "  size: " + std::to_string(header.getFullSize()) + " bytes\n";
    result += "  SQN: " + std::to_string(header.getSQN()) + "\n";
    result += "  command: 0x" + to_hex(header.commandCode) + "\n";
    result += "  data size: " + std::to_string(data.size()) + " bytes\n";
    result += "  CRC: 0x" + to_hex(CRC);
    result += " (" + std::string(verifyCRC() ? "valid" : "INVALID") + ")\n";
    result += "}";
    return result;
    }

std::string SimplePacket::to_hex(uint8_t value) {
    std::stringstream ss;
    ss << std::hex << std::setw(2) << std::setfill('0') << (int)value;
    return ss.str();
    }

PacketFactory::PacketFactory() {
    registerCreator(0x6A, &PacketFactory::createBuzzerPacket);
    registerCreator(0x60, &PacketFactory::createCommand60Packet);
    }

PacketFactory& PacketFactory::instance() {
    static PacketFactory factory;
    return factory;
    }

void PacketFactory::registerCreator(uint8_t commandCode, Creator creator) {
    creators_[commandCode] = creator;
    }

std::shared_ptr<Packet> PacketFactory::createPacket(const InputPacketHeader& header, const std::vector<uint8_t>& data) {
    auto it = creators_.find(header.commandCode);
    if (it != creators_.end()) {
        return it->second(header, data);
        }
    return createSimplePacket(header, data);
    }

std::shared_ptr<Packet> PacketFactory::createBuzzerPacket(const InputPacketHeader& header, const std::vector<uint8_t>& data) {
    if (data.size() != sizeof(DataCommandBUZ)) {
        return nullptr;
        }

    auto packet = std::make_shared<BuzzerPacket>();
    packet->header = header;
    packet->data = data;
    std::memcpy(&packet->buzData, data.data(), sizeof(DataCommandBUZ));
    return packet;
    }

std::shared_ptr<Packet> PacketFactory::createCommand60Packet(const InputPacketHeader& header, const std::vector<uint8_t>& data) {
    if (!data.empty()) {
        return nullptr;
        }

    auto packet = std::make_shared<Command60Packet>();
    packet->header = header;
    packet->data = data;
    return packet;
    }

std::shared_ptr<Packet> PacketFactory::createSimplePacket(const InputPacketHeader& header, const std::vector<uint8_t>& data) {
    auto packet = std::make_shared<SimplePacket>();
    packet->header = header;
    packet->data = data;
    return packet;
    }

SimpleParser::SimpleParser() : state_(State::WAITING_START), expectedSize_(0) {}

void SimpleParser::push(uint8_t b) {
    if (state_ == State::ERROR || state_ == State::COMPLETE) {
        reset();
        }

    buffer_.push_back(b);

    if (state_ == State::WAITING_START) {
        if (b == 0x53) {
            state_ = State::READING_HEADER;
            } else {
            buffer_.clear();
            }
        return;
        }

    if (state_ == State::READING_HEADER) {
        if (buffer_.size() >= sizeof(InputPacketHeader)) {
            InputPacketHeader header;
            std::memcpy(&header, buffer_.data(), sizeof(InputPacketHeader));

            if (header.startByte != 0x53) {
                state_ = State::ERROR;
                return;
                }

            expectedSize_ = header.getFullSize();

            if (expectedSize_ < sizeof(InputPacketHeader) + 1) {
                state_ = State::ERROR;
                return;
                }

            state_ = State::READING_DATA;
            }
        return;
        }

    if (state_ == State::READING_DATA) {
        if (buffer_.size() >= expectedSize_) {
            createPacket();
            }
        return;
        }
    }

std::shared_ptr<Packet> SimpleParser::get_packet() {
    if (state_ == State::COMPLETE) {
        state_ = State::WAITING_START;
        std::shared_ptr<Packet> packet = currentPacket_;
        currentPacket_ = nullptr;
        buffer_.clear();
        return packet;
        }
    return nullptr;
    }

void SimpleParser::reset() {
    state_ = State::WAITING_START;
    buffer_.clear();
    currentPacket_ = nullptr;
    expectedSize_ = 0;
    }

bool SimpleParser::has_packet() const {
    return state_ == State::COMPLETE;
    }

bool SimpleParser::in_error() const {
    return state_ == State::ERROR;
    }

void SimpleParser::createPacket() {
    if (buffer_.size() < expectedSize_) {
        state_ = State::ERROR;
        return;
        }

    InputPacketHeader header;
    std::memcpy(&header, buffer_.data(), sizeof(InputPacketHeader));

    uint16_t fullSize = header.getFullSize();
    if (fullSize != expectedSize_ || fullSize != buffer_.size()) {
        state_ = State::ERROR;
        return;
        }

    size_t dataSize = fullSize - sizeof(InputPacketHeader) - 1;
    std::vector<uint8_t> packetData;
    packetData.resize(dataSize);

    if (dataSize > 0) {
        std::memcpy(packetData.data(),
            buffer_.data() + sizeof(InputPacketHeader),
            dataSize);
        }

    auto packet = PacketFactory::instance().createPacket(header, packetData);
    if (!packet) {
        state_ = State::ERROR;
        return;
        }

    packet->CRC = buffer_[fullSize - 1];

    if (packet->validate() && packet->verifyCRC() && packet->validateCommand()) {
        currentPacket_ = packet;
        state_ = State::COMPLETE;
        } else {
        state_ = State::ERROR;
        }

    buffer_.clear();
    }