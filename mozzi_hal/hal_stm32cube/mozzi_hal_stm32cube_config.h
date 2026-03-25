/*
 * mozzi_hal_stm32cube_config.h
 *
 * STM32 CubeIDE / HAL specific configuration for Mozzi HAL.
 *
 * Users should configure these defines in their project settings or
 * in a user_mozzi_config.h included before mozzi_hal.h.
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#ifndef MOZZI_HAL_STM32CUBE_CONFIG_H_
#define MOZZI_HAL_STM32CUBE_CONFIG_H_

/*
 * ============================================================
 *  Timer Configuration
 * ============================================================
 *  Specify which TIM peripheral to use for audio-rate interrupts.
 *  The timer must be initialized in CubeMX / user code and its
 *  handle provided here.
 *
 *  Example: For TIM2 on STM32F4:
 *    #define MOZZI_HAL_STM32_AUDIO_TIM       TIM2
 *    #define MOZZI_HAL_STM32_AUDIO_TIM_IRQn  TIM2_IRQn
 */
#ifndef MOZZI_HAL_STM32_AUDIO_TIM
#define MOZZI_HAL_STM32_AUDIO_TIM        TIM6
#endif

#ifndef MOZZI_HAL_STM32_AUDIO_TIM_IRQn
#define MOZZI_HAL_STM32_AUDIO_TIM_IRQn   TIM6_DAC_IRQn
#endif

/*
 * ============================================================
 *  Audio Output Configuration
 * ============================================================
 *  Select output method:
 *    MOZZI_HAL_OUTPUT_PWM  - Timer PWM output on a GPIO pin
 *    MOZZI_HAL_OUTPUT_DAC  - Internal DAC (STM32F1/F3/F4/F7/H7/L4 etc.)
 *    MOZZI_HAL_OUTPUT_I2S  - External I2S DAC
 */
#ifndef MOZZI_HAL_AUDIO_OUTPUT_MODE
#define MOZZI_HAL_AUDIO_OUTPUT_MODE  MOZZI_HAL_OUTPUT_DAC
#endif

/*
 * For PWM output: specify timer and channel.
 *   MOZZI_HAL_STM32_PWM_TIM      - TIM peripheral for PWM carrier
 *   MOZZI_HAL_STM32_PWM_CHANNEL  - Channel (TIM_CHANNEL_1, etc.)
 *   MOZZI_HAL_STM32_PWM_PORT     - GPIO port (GPIOA, etc.)
 *   MOZZI_HAL_STM32_PWM_PIN      - GPIO pin  (GPIO_PIN_8, etc.)
 */
#ifndef MOZZI_HAL_STM32_PWM_TIM
#define MOZZI_HAL_STM32_PWM_TIM       TIM1
#endif
#ifndef MOZZI_HAL_STM32_PWM_CHANNEL
#define MOZZI_HAL_STM32_PWM_CHANNEL   TIM_CHANNEL_1
#endif

/*
 * For DAC output: specify channel.
 *   MOZZI_HAL_STM32_DAC_CHANNEL - DAC_CHANNEL_1 or DAC_CHANNEL_2
 */
#ifndef MOZZI_HAL_STM32_DAC_CHANNEL
#define MOZZI_HAL_STM32_DAC_CHANNEL   DAC_CHANNEL_1
#endif

/*
 * ============================================================
 *  ADC Configuration
 * ============================================================
 *  Specify which ADC peripheral to use for analog reads.
 */
#ifndef MOZZI_HAL_STM32_ADC
#define MOZZI_HAL_STM32_ADC           ADC1
#endif

/*
 * ============================================================
 *  Clock
 * ============================================================
 *  SystemCoreClock is provided by CMSIS. If your project uses
 *  a custom clock setup, ensure SystemCoreClock is updated.
 */

#endif /* MOZZI_HAL_STM32CUBE_CONFIG_H_ */
