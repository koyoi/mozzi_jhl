/*
 * mozzi_hal_config.h
 *
 * Build-time configuration for the Mozzi HAL layer.
 * Users should define MOZZI_HAL_PLATFORM before including this file
 * (or via compiler flags) to select the target platform.
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#ifndef MOZZI_HAL_CONFIG_H_
#define MOZZI_HAL_CONFIG_H_

/*
 * Platform selection.
 * Define one of these via compiler flags or in your project config:
 *   MOZZI_HAL_PLATFORM_ARDUINO      - Arduino framework (existing Mozzi behaviour)
 *   MOZZI_HAL_PLATFORM_STM32CUBE    - STM32 CubeIDE / HAL (bare-metal, no Arduino)
 *   MOZZI_HAL_PLATFORM_DESKTOP      - Desktop (for testing / offline rendering)
 */

#define MOZZI_HAL_PLAT_ARDUINO    1
#define MOZZI_HAL_PLAT_STM32CUBE  2
#define MOZZI_HAL_PLAT_DESKTOP    3

#if !defined(MOZZI_HAL_PLATFORM)
  /* Auto-detect: if Arduino.h is available, assume Arduino platform */
  #if defined(ARDUINO)
    #define MOZZI_HAL_PLATFORM MOZZI_HAL_PLAT_ARDUINO
  #elif defined(STM32F0) || defined(STM32F1) || defined(STM32F2) || defined(STM32F3) || \
        defined(STM32F4) || defined(STM32F7) || defined(STM32H7) || defined(STM32L0) || \
        defined(STM32L1) || defined(STM32L4) || defined(STM32G0) || defined(STM32G4) || \
        defined(STM32WB) || defined(USE_HAL_DRIVER)
    #define MOZZI_HAL_PLATFORM MOZZI_HAL_PLAT_STM32CUBE
  #else
    #define MOZZI_HAL_PLATFORM MOZZI_HAL_PLAT_DESKTOP
  #endif
#endif

/*
 * Audio configuration defaults.
 * These can be overridden by the user before including mozzi_hal.h
 */

#ifndef MOZZI_HAL_AUDIO_RATE
#define MOZZI_HAL_AUDIO_RATE 16384
#endif

#ifndef MOZZI_HAL_AUDIO_BITS
#define MOZZI_HAL_AUDIO_BITS 16
#endif

#ifndef MOZZI_HAL_AUDIO_CHANNELS
#define MOZZI_HAL_AUDIO_CHANNELS 1
#endif

#ifndef MOZZI_HAL_CONTROL_RATE
#define MOZZI_HAL_CONTROL_RATE 64
#endif

#ifndef MOZZI_HAL_AUDIO_OUTPUT_MODE
#define MOZZI_HAL_AUDIO_OUTPUT_MODE MOZZI_HAL_OUTPUT_PWM
#endif

#ifndef MOZZI_HAL_OUTPUT_BUFFER_SIZE
#define MOZZI_HAL_OUTPUT_BUFFER_SIZE 256
#endif

/*
 * Platform-specific configuration includes.
 * Each platform can define additional defaults or override generic ones.
 */
#if (MOZZI_HAL_PLATFORM == MOZZI_HAL_PLAT_STM32CUBE)
  #include "hal_stm32cube/mozzi_hal_stm32cube_config.h"
#endif

#endif /* MOZZI_HAL_CONFIG_H_ */
