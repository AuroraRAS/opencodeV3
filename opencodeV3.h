#ifndef OPENCODEV3_H
#define OPENCODEV3_H

#include <stdint.h>

#pragma pack(push,1)
typedef struct {
    uint8_t  len;        // [0]  always 0x10
    uint8_t  opcode;     // [1]  always 0x30 ('0') — V3 command-family identifier
    uint8_t  rsv1;       // [2]  0
    uint8_t  rsv2;       // [3]  0
    uint16_t tx_count;   // [4-5] incrementing frame counter
    uint16_t type;       // [6-7] device/function type (ToolV3.TYPE_*)
    uint32_t addr32;     // [8-11] lower 32 bits of device address/ID
    union {
        uint8_t _1[12];
        uint16_t _2[6];
        uint32_t _4[3];
    } payload;
} blevb_v3_cmd0x30_plain_t;
#pragma pack(pop)

int ble_v3_encoder(const uint8_t *input,
                   int seed,
                   uint8_t *output,
                   int nonzero);

// void opencodeV3_AidOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool);
// void opencodeV3_BathOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool);
void opencodeV3_Binding
    (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool bind);
void opencodeV3_Dimming
    (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, uint8_t orange, uint8_t white);
void opencodeV3_DimmingNight
    (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1);
// void opencodeV3_DryOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool);
// void opencodeV3_FanMode
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, short);
// void opencodeV3_FanSpeed
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, short, short);
// void opencodeV3_FanSwayOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, int);
// void opencodeV3_GenericOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool);
void opencodeV3_LampOnOff
    (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool lamp_on);
// void opencodeV3_RgbAuto
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool);
// void opencodeV3_RgbOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, int);
// void opencodeV3_RgbSwitch
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, int, int, int);
// void opencodeV3_SceneOn
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1);
// void opencodeV3_SceneReset
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, int);
// void opencodeV3_SceneSet
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, int);
// void opencodeV3_SceneSwitch
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, int);
// void opencodeV3_SwingOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool);
// void opencodeV3_Temperature
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, short, short);
// void opencodeV3_TimingClose
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, int);
// void opencodeV3_Ventilation
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, short);
// void opencodeV3_WarmOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, int, bool);
// void opencodeV3_WindDircOnOff
//     (uint8_t * buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool);

#endif // OPENCODEV3_H
