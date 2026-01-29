#pragma once
#include "includs.hpp"
#include "InputPacketHeader.hpp"
#include "DataCommands.hpp"
#pragma pack(pop)

class Packet {
   public:
   uint8_t CRC;
   std::vector<uint8_t> data;
   InputPacketHeader header;

   virtual ~Packet() = default;
   virtual std::string to_string() const = 0;
   void calculateCRC();
   bool verifyCRC() const;
   virtual bool validate() const;
   virtual bool validateCommand() const;
   };

class SimplePacket : public Packet {
   public:
   std::string to_string() const override;
   private:
   static std::string to_hex(uint8_t value);
   };

class BuzzerPacket : public Packet {
   public:
   DataCommandBUZ buzData;
   std::string to_string() const override;
   bool validateCommand() const override;
   };

class Command60Packet : public Packet {
   public:
   std::string to_string() const override;
   bool validateCommand() const override;
   };

   