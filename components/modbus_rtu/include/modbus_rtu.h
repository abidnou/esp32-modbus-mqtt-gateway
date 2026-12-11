#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H
/* Portable Modbus RTU master helpers (no ESP-IDF dependency -> unit-tested on a PC). */
#include <stdint.h>
#include <stddef.h>

#define MB_FC_READ_HOLDING  0x03
#define MB_FC_READ_INPUT    0x04

typedef enum {
    MB_OK = 0,
    MB_ERR_SHORT   = -1,   /* frame too short */
    MB_ERR_CRC     = -2,
    MB_ERR_SLAVE   = -3,   /* answer from another slave id */
    MB_ERR_FUNC    = -4,   /* unexpected function code */
    MB_ERR_LEN     = -5,   /* byte count does not match */
    MB_ERR_EXCEPT  = -6,   /* slave returned an exception (code in *exc) */
} mb_status_t;

uint16_t mb_crc16(const uint8_t *data, size_t len);

/* Build a "read registers" request (8 bytes). Returns the frame length. */
size_t mb_build_read(uint8_t *out, uint8_t slave, uint8_t func, uint16_t start, uint16_t count);

/* Parse the response; copies `count` registers (big-endian on the wire) into regs[]. */
mb_status_t mb_parse_read(const uint8_t *rx, size_t len, uint8_t slave, uint8_t func,
                          uint16_t count, uint16_t *regs, uint8_t *exc);

/* IEEE-754 float from two registers, high word first (Eastron/most meters). */
float mb_regs_to_float(uint16_t hi, uint16_t lo);

#endif
