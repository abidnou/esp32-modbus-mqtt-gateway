#include "modbus_rtu.h"
#include <string.h>

uint16_t mb_crc16(const uint8_t *d, size_t n)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < n; i++) {
        crc ^= d[i];
        for (int b = 0; b < 8; b++) crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
    }
    return crc;
}

size_t mb_build_read(uint8_t *o, uint8_t slave, uint8_t func, uint16_t start, uint16_t count)
{
    o[0] = slave; o[1] = func;
    o[2] = (uint8_t)(start >> 8); o[3] = (uint8_t)start;
    o[4] = (uint8_t)(count >> 8); o[5] = (uint8_t)count;
    uint16_t crc = mb_crc16(o, 6);
    o[6] = (uint8_t)crc; o[7] = (uint8_t)(crc >> 8);     /* CRC is sent low byte first */
    return 8;
}

mb_status_t mb_parse_read(const uint8_t *rx, size_t len, uint8_t slave, uint8_t func,
                          uint16_t count, uint16_t *regs, uint8_t *exc)
{
    if (len < 5) return MB_ERR_SHORT;
    uint16_t crc = mb_crc16(rx, len - 2);
    if (rx[len - 2] != (uint8_t)crc || rx[len - 1] != (uint8_t)(crc >> 8)) return MB_ERR_CRC;
    if (rx[0] != slave) return MB_ERR_SLAVE;
    if (rx[1] == (uint8_t)(func | 0x80u)) { if (exc) *exc = rx[2]; return MB_ERR_EXCEPT; }
    if (rx[1] != func) return MB_ERR_FUNC;
    if (rx[2] != count * 2u || len != (size_t)(5u + rx[2])) return MB_ERR_LEN;
    for (uint16_t i = 0; i < count; i++) regs[i] = (uint16_t)((rx[3 + 2 * i] << 8) | rx[4 + 2 * i]);
    return MB_OK;
}

float mb_regs_to_float(uint16_t hi, uint16_t lo)
{
    uint32_t u = ((uint32_t)hi << 16) | lo;
    float f; memcpy(&f, &u, sizeof f);
    return f;
}
