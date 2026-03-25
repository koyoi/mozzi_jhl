/*
 * mozzi_hal_pgmspace.h
 *
 * Platform-independent abstraction for flash/program memory reads.
 * On AVR, data marked CONSTTABLE_STORAGE is placed in PROGMEM and needs
 * special read functions. On most other platforms, flash is memory-mapped
 * and const data can be read directly.
 *
 * This header provides the same FLASH_OR_RAM_READ() and CONSTTABLE_STORAGE()
 * interface as Mozzi's original mozzi_pgmspace.h, but without depending
 * on Arduino.h or hardware_defines.h.
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#ifndef MOZZI_HAL_PGMSPACE_H_
#define MOZZI_HAL_PGMSPACE_H_

#include "mozzi_hal_types.h"

/*
 * Platform detection for PROGMEM handling.
 *
 * MOZZI_HAL_NEED_PROGMEM:
 *   1 = AVR-style platforms where const tables are in a separate address space
 *       and need pgm_read_*() functions.
 *   0 = All other platforms where flash is memory-mapped (ARM, ESP, x86, etc.)
 */

#if defined(__AVR__)
  #define MOZZI_HAL_NEED_PROGMEM 1
#else
  #define MOZZI_HAL_NEED_PROGMEM 0
#endif


#if MOZZI_HAL_NEED_PROGMEM

/*--- AVR: use avr-libc pgmspace ---*/
#include <avr/pgmspace.h>

#ifdef __cplusplus
template<typename T> inline bool mozzi_hal_is_const_pointer(T*) { return false; }
template<typename T> inline bool mozzi_hal_is_const_pointer(const T*) { return true; }

template<typename T> inline T mozzi_hal_pgm_read(const T* address) {
    static_assert(sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4, "Unsupported type size for PROGMEM read");
    switch (sizeof(T)) {
        case 1: return (T) pgm_read_byte_near(address);
        case 2: return (T) pgm_read_word_near(address);
        case 4: return (T) pgm_read_dword_near(address);
    }
    return *address; /* unreachable */
}
template<> inline float mozzi_hal_pgm_read(const float* address) {
    return pgm_read_float_near(address);
}

template<typename T> inline T FLASH_OR_RAM_READ(T* address) {
    if (mozzi_hal_is_const_pointer(address)) {
        return mozzi_hal_pgm_read(address);
    }
    return *address;
}
#endif /* __cplusplus */

#define CONSTTABLE_STORAGE(X) const X __attribute__((section(".progmem.data")))

#else /* !MOZZI_HAL_NEED_PROGMEM */

/*--- Non-AVR: flash is memory-mapped, read directly ---*/

#ifdef __cplusplus
template<typename T> inline T FLASH_OR_RAM_READ(T* address) {
    return *address;
}
#endif

#define CONSTTABLE_STORAGE(X) const X

#endif /* MOZZI_HAL_NEED_PROGMEM */

#endif /* MOZZI_HAL_PGMSPACE_H_ */
