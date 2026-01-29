#pragma once
#include "includs.hpp"
#pragma pack(push, 1)

struct DataCommandBUZ {
   uint8_t readerNumber;
   uint8_t tonCode;
   uint8_t onTime;
   uint8_t offTime;
   uint8_t count;
   };
