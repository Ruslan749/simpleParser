#ifndef SIMPLE_PARSER_HPP
#define SIMPLE_PARSER_HPP

#include "includs.hpp"
#include "Packet.hpp"
#include "PacketFactory.hpp"

class SimpleParser {
    public:
    SimpleParser();
    void push(uint8_t b);
    std::shared_ptr<Packet> get_packet();

    template<typename T>
    std::shared_ptr<T> get_typed_packet();

    void reset();
    bool has_packet() const;
    bool in_error() const;

    private:
    enum class State {
        WAITING_START,
        READING_HEADER,
        READING_DATA,
        COMPLETE,
        ERROR
        };

    State state_;
    std::vector<uint8_t> buffer_;
    std::shared_ptr<Packet> currentPacket_;
    uint16_t expectedSize_;

    void createPacket();
    };

template<typename T>
std::shared_ptr<T> SimpleParser::get_typed_packet() {
    auto packet = get_packet();
    if (!packet) return nullptr;
    return std::dynamic_pointer_cast<T>(packet);
    }


#endif // SIMPLE_PARSER_HPP