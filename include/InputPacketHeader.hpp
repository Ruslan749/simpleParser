#pragma once
#include "includs.hpp"
#pragma pack(push, 1)

struct InputPacketHeader {
   uint8_t startByte;
   uint8_t address;
   uint8_t sizeLow;
   uint8_t sizeHigh;
   uint8_t SQN;
   uint8_t commandCode;

   uint16_t getFullSize() const;
   void setFullSize(uint16_t size);
   uint8_t getSQN() const;
   void setSQN(uint8_t sqn);
   uint8_t getCommand() const;
   };