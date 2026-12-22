#pragma once

#include <cstdint>

struct Data {
    uint8_t day;    // 1..31
    uint8_t month;  // 1..12
    int year;       // полный год
    uint8_t hour;   // 0..23
    uint8_t minute; // 0..59
    uint8_t second; // 0..60
};

Data data();
