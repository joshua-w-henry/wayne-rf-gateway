#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace Artika {
struct Command { const char* name; uint8_t code; };
// Community observations, not yet validated on our REM-ARTC-2.
constexpr Command commands[] = {
    {"light",0x05}, {"fan",0x30}, {"low",0x33}, {"medium",0x1A},
    {"high",0x32}, {"reverse",0x1B}, {"brighter",0x19}, {"dimmer",0x35},
    {"cooler",0x18}, {"warmer",0x37}, {"timer1",0x16}, {"timer4",0x36},
    {"beep",0x08}
};
inline const Command* byCode(uint8_t code) {
    for (const auto& c : commands) if (c.code == code) return &c;
    return nullptr;
}
inline const Command* byName(const char* name) {
    for (const auto& c : commands) if (!strcmp(c.name,name)) return &c;
    return nullptr;
}
constexpr uint32_t packet(uint16_t address, uint8_t code) {
    return (static_cast<uint32_t>(address) << 8) | code;
}
}
