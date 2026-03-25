/*
 * mozzi_hal_types.h
 *
 * Portable type definitions for Mozzi.
 * This header replaces the dependency on Arduino.h for type definitions,
 * making Mozzi's DSP code compilable without the Arduino framework.
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#ifndef MOZZI_HAL_TYPES_H_
#define MOZZI_HAL_TYPES_H_

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
#include <cstdint>
#include <cstddef>
#include <climits>
#include <type_traits>
#endif

/* ---- Byte type ---- */
#ifndef byte
typedef uint8_t byte;
#endif

/* ---- Common Arduino-style type aliases ---- */
#ifndef uchar
typedef unsigned char uchar;
#endif
#ifndef uint
typedef unsigned int uint;
#endif
#ifndef ulong
typedef unsigned long ulong;
#endif

/* ---- constrain() macro ---- */
/* Used extensively in AudioOutput.h and DSP code */
#ifndef constrain
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#endif

/* ---- min / max ---- */
#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) ((a) > (b) ? (a) : (b))
#endif

/* ---- abs ---- */
#ifndef abs
#define abs(x) ((x) >= 0 ? (x) : -(x))
#endif

/* ---- map() function (Arduino-compatible) ---- */
#ifdef __cplusplus
static inline long map(long x, long in_min, long in_max, long out_min, long out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}
#endif

/* ---- LOW / HIGH ---- */
#ifndef LOW
#define LOW  0
#endif
#ifndef HIGH
#define HIGH 1
#endif

/* ---- INPUT / OUTPUT ---- */
#ifndef INPUT
#define INPUT  0
#endif
#ifndef OUTPUT
#define OUTPUT 1
#endif

#endif /* MOZZI_HAL_TYPES_H_ */
