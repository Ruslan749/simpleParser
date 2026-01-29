#pragma once
#include "Packet.hpp"

class PacketFactory {
   public:
   using Creator = std::function<std::shared_ptr<Packet>(const InputPacketHeader&, const std::vector<uint8_t>&)>;

   static PacketFactory& instance();
   void registerCreator(uint8_t commandCode, Creator creator);
   std::shared_ptr<Packet> createPacket(const InputPacketHeader& header, const std::vector<uint8_t>& data);

   private:
   PacketFactory();
   static std::shared_ptr<Packet> createBuzzerPacket(const InputPacketHeader& header, const std::vector<uint8_t>& data);
   static std::shared_ptr<Packet> createCommand60Packet(const InputPacketHeader& header, const std::vector<uint8_t>& data);
   static std::shared_ptr<Packet> createSimplePacket(const InputPacketHeader& header, const std::vector<uint8_t>& data);

   std::unordered_map<uint8_t, Creator> creators_;
   };
