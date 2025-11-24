#include "opencodeV3.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "aes.h"

static const uint8_t blev3_sbox128[128] = {
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc,
    0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a,
    0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85,
    0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5,
    0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c,
    0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9,
    0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94,
    0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68,
    0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

static uint16_t blev3_crc16_ccitt(const uint8_t *data, uint16_t seed)
{
    uint16_t crc = seed;
    // 22 bytes, fixed length
    for (int i = 0; i < 22; ++i) {
        crc ^= (uint16_t)data[i] << 8;
        for (int bit = 0; bit < 8; ++bit) {
            if ((crc & 0x8000u) == 0) {
                crc <<= 1;
            } else {
                crc = (uint16_t)((crc << 1) ^ 0x1021u);
            }
        }
    }
    return crc;
}

static uint16_t load_le16(const uint8_t *p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static uint32_t load_le32(const uint8_t *p)
{
    return  (uint32_t)p[0]
            | ((uint32_t)p[1] << 8)
            | ((uint32_t)p[2] << 16)
            | ((uint32_t)p[3] << 24);
}

int ble_v3_encoder(const uint8_t *input,
                   int seed,
                   uint8_t *output,
                   int nonzero)
{
// ---- 1. Parameter check ----
    if (input == NULL) {
        return 1;
    }
    if (output == NULL || nonzero == 0) {
        return 2;
    }
// ---- 2. Flag handling ----
// bMask starts as the upper 5 bits of input[0x16] (lower 3 bits cleared)
    uint8_t bMask = (uint8_t)(input[0x16] & 0xF8);
    uint8_t bFlag = 0;

    switch (input[0]) {
    case 0x30:
        bMask |= 0x01; // corresponds to bMask |= 1
        bFlag = 0x00;
        break;

    case 0x11:
        bMask |= 0x02;
        bFlag = 0x80;
        break;

    case 0x10:
        bFlag = 0x80;
        break;

    default:
        // no additional processing for other values
        break;
    }
// ---- 3. Pseudorandom number ----
    srand((seed & 0xFFFF) + 0x99);
    int rnd = rand();
    uint8_t rndLow  = (uint8_t)(rnd);        // lower 8 bits
    uint8_t rndHigh = (uint8_t)(rnd >> 8);   // next-lower 8 bits
// ---- 4. Build AES-128 key ----
    uint8_t aesKey[16];
    // Copy the last 16 bytes of the S-box first
    memcpy(aesKey,
           &blev3_sbox128[sizeof(blev3_sbox128) - sizeof(aesKey)],
           sizeof(aesKey));
    // Then overwrite the first few bytes (preserving original behavior)
    aesKey[0] = rndLow;
    aesKey[1] = rndHigh;
    aesKey[2] = input[4];
// ---- 5. Assemble the 16-byte encryption block ----
    uint8_t block[16] = {0};

    block[0] = (uint8_t)(input[2] | bFlag);
    block[1] = input[3];
    block[2] = aesKey[2];
    // input[6..7] as little-endian 16-bit
    {
        uint16_t v = load_le16(&input[6]);
        block[3] = (uint8_t)(v & 0xFF);
        block[4] = (uint8_t)(v >> 8);
    }
    // input[8..11] as little-endian 32-bit, split into 4 bytes
    {
        uint32_t v = load_le32(&input[8]);
        block[5] = (uint8_t)(v & 0xFF);
        block[6] = (uint8_t)((v >> 8) & 0xFF);
        block[7] = (uint8_t)((v >> 16) & 0xFF);
        block[8] = (uint8_t)((v >> 24) & 0xFF);
    }

    block[9] = input[0x0C];
    // input[0x0E..0x11] copied as little-endian 32-bit
    {
        uint32_t v = load_le32(&input[0x0E]);
        block[10] = (uint8_t)(v & 0xFF);
        block[11] = (uint8_t)((v >> 8) & 0xFF);
        block[12] = (uint8_t)((v >> 16) & 0xFF);
        block[13] = (uint8_t)((v >> 24) & 0xFF);
    }
    // input[0x12..0x13], two bytes
    block[14] = input[0x12];
    block[15] = input[0x13];

    // 0x16 % 16 = 6; original code: “(block[6] & 0xF8) | (bMask & 0x07)”
    block[6] = (uint8_t)((block[6] & 0xF8) | (bMask & 0x07));
// ---- 6. AES-ECB encryption ----
    struct AES_ctx ctx;
    AES_init_ctx(&ctx, aesKey);
    AES_ECB_encrypt(&ctx, block);
// ---- 7. The first two bytes of block must not both be zero ----
    if (block[0] == 0x00 && block[1] == 0x00) {
        block[0] = 0xFF;
        block[1] = 0xFF;
    }
// ---- 8. Construct output buffer ----
    // At least bytes [0..30] are used; clear 32 bytes first
    memset(output, 0, 32);
// The protocol header (little-endian platform) in the original code is:
    //   output[0..3] = {0x02, 0x01, 0x02, 0x1b}
    //   output[4..5] = {0x16, 0xF0}
    output[0] = 0x02;
    output[1] = 0x01;
    output[2] = 0x02;
    output[3] = 0x1B;
    output[4] = 0x16;
    output[5] = 0xF0;
    // Byte 6 is fixed to 8
    output[6] = 8;
    // Byte 7 is input[1]
    output[7] = input[1];
    // Byte 8 is input[2] | bFlag
    output[8] = (uint8_t)(input[2] | bFlag);
// ---- 9. Assemble the 18-byte payload before XOR ----
    uint8_t xor_input[18];

    xor_input[0]  = input[3];
    xor_input[1]  = input[4];
    // in[6..7]
    xor_input[2]  = input[6];
    xor_input[3]  = input[7];
    // in[8..9]
    xor_input[4]  = input[8];
    xor_input[5]  = input[9];
    xor_input[6]  = input[10];
    xor_input[7]  = input[11];
    xor_input[8]  = input[0x0C];
    // in[0x0E..0x0F]
    xor_input[9]  = input[0x0E];
    xor_input[10] = input[0x0F];
    // in[0x10..0x13]
    xor_input[11] = input[0x10];
    xor_input[12] = input[0x11];
    xor_input[13] = input[0x12];
    xor_input[14] = input[0x13];
    // Append the first two bytes of the encrypted block
    xor_input[15] = block[0];
    xor_input[16] = block[1];
    // The last byte is bMask (including previously OR'ed bits)
    xor_input[17] = bMask;
// ---- 10. S-box + rndLow obfuscation of these 18 bytes ----
    uint8_t group_offset = (uint8_t)((input[2] & 0x03) * 0x20);

    for (int i = 0; i < 18; ++i) {
        uint8_t index = (uint8_t)(((rnd + (i + 9)) & 0x1F) + group_offset);
        uint8_t table_val = blev3_sbox128[index];

        xor_input[i] = (uint8_t)(xor_input[i] ^ (table_val ^ rndLow));
    }
    // Write into output[9..26]
    memcpy(&output[9], xor_input, sizeof(xor_input));
// ---- 11. Write random low/high bytes ----
    output[27] = rndLow;
    output[28] = rndHigh;
// ---- 12. Compute CRC: 22 bytes starting from output[7] ----
    uint16_t crc = blev3_crc16_ccitt(&output[7], (uint16_t)(~rnd));

    output[29] = (uint8_t)(crc & 0xFF);
    output[30] = (uint8_t)(crc >> 8);

    return 0;
}

static blevb_v3_cmd0x30_plain_t v3plain(uint16_t type, uint32_t addr, uint8_t cmd1)
{
    blevb_v3_cmd0x30_plain_t result = {0};
    result.len = 0x10;
    result.opcode = 0x30;
    result.tx_count = 1;
    result.type = type;
    result.addr32 = addr;
    result.payload._1[0] = cmd1;
    return result;
}

void opencodeV3_Dimming(uint8_t *buf, uint16_t type, uint32_t addr, uint8_t cmd1, uint8_t orange, uint8_t white)
{
    blevb_v3_cmd0x30_plain_t plain = v3plain(type, addr, cmd1);
    plain.payload._1[2] = 0x21;
    plain.payload._1[6] = orange;
    plain.payload._1[7] = white;
    ble_v3_encoder((char*)&plain, 16, buf, 31);
}

void opencodeV3_DimmingNight(uint8_t *buf, uint16_t type, uint32_t addr, uint8_t cmd1)
{
    blevb_v3_cmd0x30_plain_t plain = v3plain(type, addr, cmd1);
    plain.payload._1[2] = 0x23;
    ble_v3_encoder((char*)&plain, 16, buf, 31);
}

void opencodeV3_Binding(uint8_t *buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool bind)
{
    blevb_v3_cmd0x30_plain_t plain = v3plain(type, addr, cmd1);
    plain.payload._4[0] = (uint)(ushort)((short)bind * -0x1d + 0x45) << 0x10;
    ble_v3_encoder((char*)&plain, 16, buf, 31);
}

void opencodeV3_LampOnOff(uint8_t *buf, uint16_t type, uint32_t addr, uint8_t cmd1, bool lamp_on)
{
    blevb_v3_cmd0x30_plain_t plain = v3plain(type, addr, cmd1);
    plain.payload._4[0] = (uint)(ushort)(0x11 - (short)lamp_on) << 0x10;
    ble_v3_encoder((char*)&plain, 16, buf, 31);
}
