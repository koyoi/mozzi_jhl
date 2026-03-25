/*
 * mozzi_hal_stm32cube.h
 *
 * STM32 CubeIDE / HAL implementation of the Mozzi HAL.
 * This implements mozzi_hal.h using STM32 HAL drivers directly,
 * without any Arduino framework dependency.
 *
 * Supported STM32 families: STM32F0/F1/F2/F3/F4/F7, STM32L0/L1/L4,
 * STM32G0/G4, STM32H7, STM32WB (any family supported by STM32 HAL).
 *
 * Usage in CubeIDE project:
 *   1. Add mozzi_hal/ to your include paths
 *   2. Define MOZZI_HAL_PLATFORM_STM32CUBE (or let auto-detect work)
 *   3. Configure peripherals in mozzi_hal_stm32cube_config.h or CubeMX
 *   4. Call mozzi_hal_stm32cube_init() early in main()
 *   5. Include mozzi_hal_stm32cube.c in your build
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#ifndef MOZZI_HAL_STM32CUBE_H_
#define MOZZI_HAL_STM32CUBE_H_

#include "../mozzi_hal.h"

/*
 * Include the appropriate STM32 HAL header.
 * In a CubeIDE project, the device-specific header (e.g. stm32f4xx_hal.h)
 * is typically already included via the project's main.h.
 * We include the generic entry point here as a fallback.
 */
#if defined(STM32F0)
  #include "stm32f0xx_hal.h"
#elif defined(STM32F1)
  #include "stm32f1xx_hal.h"
#elif defined(STM32F2)
  #include "stm32f2xx_hal.h"
#elif defined(STM32F3)
  #include "stm32f3xx_hal.h"
#elif defined(STM32F4)
  #include "stm32f4xx_hal.h"
#elif defined(STM32F7)
  #include "stm32f7xx_hal.h"
#elif defined(STM32H7)
  #include "stm32h7xx_hal.h"
#elif defined(STM32L0)
  #include "stm32l0xx_hal.h"
#elif defined(STM32L1)
  #include "stm32l1xx_hal.h"
#elif defined(STM32L4)
  #include "stm32l4xx_hal.h"
#elif defined(STM32G0)
  #include "stm32g0xx_hal.h"
#elif defined(STM32G4)
  #include "stm32g4xx_hal.h"
#elif defined(STM32WB)
  #include "stm32wbxx_hal.h"
#elif defined(USE_HAL_DRIVER)
  /* User must ensure the correct HAL header is included */
#else
  #error "STM32 family not detected. Define STM32Fx or include the HAL header manually."
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ============================================================
 *  Internal State
 * ============================================================
 */

/** Call this once from main() before using any Mozzi HAL functions.
 *  It does NOT start audio output — call mozziHAL_timerStart() for that. */
void mozzi_hal_stm32cube_init(void);

/*
 * ============================================================
 *  Timer Implementation
 * ============================================================
 */

/** Internal: timer handle used for audio rate interrupt */
extern TIM_HandleTypeDef mozzi_hal_htim_audio;

/** Internal: user callback stored by mozziHAL_timerStart() */
extern void (*mozzi_hal_audio_callback)(void);

/*
 * The user's TIM IRQ handler should call this, or use the weak
 * HAL_TIM_PeriodElapsedCallback provided in the .c file.
 */

/*
 * ============================================================
 *  DAC Implementation (if using internal DAC)
 * ============================================================
 */
#if (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_DAC)
extern DAC_HandleTypeDef mozzi_hal_hdac;
#endif

/*
 * ============================================================
 *  PWM Implementation (if using timer PWM)
 * ============================================================
 */
#if (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_PWM)
extern TIM_HandleTypeDef mozzi_hal_htim_pwm;
#endif

/*
 * ============================================================
 *  ADC Implementation
 * ============================================================
 */
#ifndef MOZZI_HAL_ANALOG_READ_NONE
extern ADC_HandleTypeDef mozzi_hal_hadc;
#endif

#ifdef __cplusplus
}
#endif

#endif /* MOZZI_HAL_STM32CUBE_H_ */
