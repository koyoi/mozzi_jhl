/*
 * mozzi_hal_stm32cube.c
 *
 * STM32 CubeIDE / HAL implementation of the Mozzi HAL interface.
 *
 * This file implements all functions declared in mozzi_hal.h using
 * STM32 HAL drivers directly (no Arduino dependency).
 *
 * Build: Add this file to your CubeIDE project sources.
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#include "mozzi_hal_stm32cube.h"

/* ================================================================
 *  Internal State
 * ================================================================ */

void (*mozzi_hal_audio_callback)(void) = NULL;

TIM_HandleTypeDef mozzi_hal_htim_audio;

#if (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_DAC)
DAC_HandleTypeDef mozzi_hal_hdac;
#endif

#if (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_PWM)
TIM_HandleTypeDef mozzi_hal_htim_pwm;
#endif

#ifndef MOZZI_HAL_ANALOG_READ_NONE
ADC_HandleTypeDef mozzi_hal_hadc;
static volatile uint16_t _mozzi_adc_last_reading = 0;
static volatile uint8_t  _mozzi_adc_complete = 0;
static uint8_t           _mozzi_adc_current_channel = 0;
#endif

/* ================================================================
 *  Initialization
 * ================================================================ */

void mozzi_hal_stm32cube_init(void) {
    /* This function assumes HAL_Init() and SystemClock_Config()
     * have already been called by the CubeIDE-generated main(). */
}

/* ================================================================
 *  Timer — Audio Rate Interrupt
 * ================================================================ */

void mozziHAL_timerStart(uint32_t rate_hz, void (*callback)(void)) {
    mozzi_hal_audio_callback = callback;

    /* Enable the timer clock — the exact __HAL_RCC_TIMx_CLK_ENABLE()
     * depends on which timer is configured. CubeMX usually handles this.
     * We assume the clock is already enabled by MX_TIMx_Init() or
     * that the user calls the appropriate enable macro. */

    TIM_TypeDef *tim_instance = MOZZI_HAL_STM32_AUDIO_TIM;

    mozzi_hal_htim_audio.Instance = tim_instance;
    mozzi_hal_htim_audio.Init.CounterMode = TIM_COUNTERMODE_UP;
    mozzi_hal_htim_audio.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    mozzi_hal_htim_audio.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    /* Calculate prescaler and period for the desired rate.
     * Timer clock = SystemCoreClock (or APB timer clock, depending on bus).
     * For simplicity, we use SystemCoreClock. Adjust if your timer is on
     * a different APB bus with a different clock divider. */
    uint32_t timer_clk = SystemCoreClock;
    uint32_t period_ticks = timer_clk / rate_hz;
    uint16_t prescaler = (uint16_t)(period_ticks / 65536);
    uint16_t overflow  = (uint16_t)(period_ticks / (prescaler + 1));

    mozzi_hal_htim_audio.Init.Prescaler = prescaler;
    mozzi_hal_htim_audio.Init.Period = overflow - 1;

    HAL_TIM_Base_Init(&mozzi_hal_htim_audio);

    /* Clear any pending interrupt and enable */
    __HAL_TIM_CLEAR_FLAG(&mozzi_hal_htim_audio, TIM_FLAG_UPDATE);

    HAL_NVIC_SetPriority(MOZZI_HAL_STM32_AUDIO_TIM_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(MOZZI_HAL_STM32_AUDIO_TIM_IRQn);

    HAL_TIM_Base_Start_IT(&mozzi_hal_htim_audio);
}

void mozziHAL_timerStop(void) {
    HAL_TIM_Base_Stop_IT(&mozzi_hal_htim_audio);
    HAL_NVIC_DisableIRQ(MOZZI_HAL_STM32_AUDIO_TIM_IRQn);
    mozzi_hal_audio_callback = NULL;
}

/*
 * Weak HAL callback — called by HAL_TIM_IRQHandler when the update
 * event fires. Users who need custom timer callbacks can override this.
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == MOZZI_HAL_STM32_AUDIO_TIM) {
        if (mozzi_hal_audio_callback) {
            mozzi_hal_audio_callback();
        }
    }
}

/* ================================================================
 *  Audio Output
 * ================================================================ */

void mozziHAL_audioOutputInit(uint8_t bits, uint8_t channels) {
    (void)channels;

#if (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_DAC)
    /*
     * Internal DAC initialization.
     * CubeMX typically generates this, but we provide a minimal setup here.
     * The user should enable the DAC clock in their CubeMX config or manually:
     *   __HAL_RCC_DAC_CLK_ENABLE();
     *   (and configure the DAC output GPIO as analog)
     */
    mozzi_hal_hdac.Instance = DAC;

    DAC_ChannelConfTypeDef sConfig = {0};
    sConfig.DAC_Trigger = DAC_TRIGGER_NONE;      /* Software trigger / direct write */
    sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;

    HAL_DAC_Init(&mozzi_hal_hdac);
    HAL_DAC_ConfigChannel(&mozzi_hal_hdac, &sConfig, MOZZI_HAL_STM32_DAC_CHANNEL);
    HAL_DAC_Start(&mozzi_hal_hdac, MOZZI_HAL_STM32_DAC_CHANNEL);

#elif (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_PWM)
    /*
     * PWM output initialization.
     * Configure the PWM timer for the required bit depth.
     * The GPIO must be configured as AF (alternate function) for the timer channel.
     */
    TIM_TypeDef *pwm_tim = MOZZI_HAL_STM32_PWM_TIM;
    mozzi_hal_htim_pwm.Instance = pwm_tim;
    mozzi_hal_htim_pwm.Init.CounterMode = TIM_COUNTERMODE_UP;
    mozzi_hal_htim_pwm.Init.Prescaler = 0;  /* No prescaler for max carrier freq */
    mozzi_hal_htim_pwm.Init.Period = (1 << bits) - 1;
    mozzi_hal_htim_pwm.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    mozzi_hal_htim_pwm.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    HAL_TIM_PWM_Init(&mozzi_hal_htim_pwm);

    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = (1 << (bits - 1));  /* Start at midpoint (silence) */
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;

    HAL_TIM_PWM_ConfigChannel(&mozzi_hal_htim_pwm, &sConfigOC, MOZZI_HAL_STM32_PWM_CHANNEL);
    HAL_TIM_PWM_Start(&mozzi_hal_htim_pwm, MOZZI_HAL_STM32_PWM_CHANNEL);

#elif (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_EXTERNAL)
    /* External output: user provides their own output mechanism */
    (void)bits;
#endif
}

void mozziHAL_audioOutputWrite(int16_t sample) {
#if (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_DAC)
    /* DAC output: shift sample to unsigned range.
     * STM32 DAC is typically 12-bit (0-4095). */
    uint16_t dac_bits = (MOZZI_HAL_AUDIO_BITS <= 12) ? MOZZI_HAL_AUDIO_BITS : 12;
    uint16_t bias = (uint16_t)(1 << (dac_bits - 1));
    uint16_t value = (uint16_t)(sample + bias);

    /* Clamp to DAC range */
    uint16_t dac_max = (uint16_t)((1 << dac_bits) - 1);
    if (value > dac_max) value = dac_max;

    uint32_t alignment = (dac_bits <= 8) ? DAC_ALIGN_8B_R : DAC_ALIGN_12B_R;
    HAL_DAC_SetValue(&mozzi_hal_hdac, MOZZI_HAL_STM32_DAC_CHANNEL, alignment, value);

#elif (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_PWM)
    uint16_t bias = (uint16_t)(1 << (MOZZI_HAL_AUDIO_BITS - 1));
    uint16_t value = (uint16_t)(sample + bias);
    __HAL_TIM_SET_COMPARE(&mozzi_hal_htim_pwm, MOZZI_HAL_STM32_PWM_CHANNEL, value);

#elif (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_EXTERNAL)
    (void)sample;
    /* User must provide their own output */
#endif
}

void mozziHAL_audioOutputWriteStereo(int16_t left, int16_t right) {
    /* For stereo on STM32, typically use DAC_CHANNEL_1 + DAC_CHANNEL_2,
     * or I2S for external DAC. For now, output left on primary channel. */
    mozziHAL_audioOutputWrite(left);

#if (MOZZI_HAL_AUDIO_OUTPUT_MODE == MOZZI_HAL_OUTPUT_DAC) && (MOZZI_HAL_AUDIO_CHANNELS > 1)
    uint16_t dac_bits = (MOZZI_HAL_AUDIO_BITS <= 12) ? MOZZI_HAL_AUDIO_BITS : 12;
    uint16_t bias = (uint16_t)(1 << (dac_bits - 1));
    uint16_t value = (uint16_t)(right + bias);
    uint16_t dac_max = (uint16_t)((1 << dac_bits) - 1);
    if (value > dac_max) value = dac_max;

    uint32_t alignment = (dac_bits <= 8) ? DAC_ALIGN_8B_R : DAC_ALIGN_12B_R;
    /* Use the other DAC channel for right */
    uint32_t other_ch = (MOZZI_HAL_STM32_DAC_CHANNEL == DAC_CHANNEL_1) ? DAC_CHANNEL_2 : DAC_CHANNEL_1;
    HAL_DAC_SetValue(&mozzi_hal_hdac, other_ch, alignment, value);
#else
    (void)right;
#endif
}

/* ================================================================
 *  ADC — Analog Input
 * ================================================================ */

#ifndef MOZZI_HAL_ANALOG_READ_NONE

void mozziHAL_adcInit(int8_t speed) {
    /*
     * ADC initialization.
     * The user should enable the ADC clock via CubeMX or manually.
     * Here we configure the ADC for single conversion, software trigger.
     */
    mozzi_hal_hadc.Instance = MOZZI_HAL_STM32_ADC;
    mozzi_hal_hadc.Init.Resolution = ADC_RESOLUTION_12B;
    mozzi_hal_hadc.Init.ScanConvMode = DISABLE;
    mozzi_hal_hadc.Init.ContinuousConvMode = DISABLE;
    mozzi_hal_hadc.Init.DiscontinuousConvMode = DISABLE;
    mozzi_hal_hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    mozzi_hal_hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    mozzi_hal_hadc.Init.NbrOfConversion = 1;

    HAL_ADC_Init(&mozzi_hal_hadc);

    /* Adjust sampling time based on speed parameter */
    (void)speed;
}

void mozziHAL_adcStartConversion(uint8_t channel) {
    _mozzi_adc_current_channel = channel;
    _mozzi_adc_complete = 0;

    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = channel;  /* ADC_CHANNEL_0 .. ADC_CHANNEL_15 */
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_15CYCLES;

    HAL_ADC_ConfigChannel(&mozzi_hal_hadc, &sConfig);
    HAL_ADC_Start(&mozzi_hal_hadc);
}

void mozziHAL_adcStartSecondRead(void) {
    _mozzi_adc_complete = 0;
    HAL_ADC_Start(&mozzi_hal_hadc);
}

uint16_t mozziHAL_adcGetReading(void) {
    return _mozzi_adc_last_reading;
}

uint8_t mozziHAL_adcIsComplete(void) {
    if (!_mozzi_adc_complete) {
        if (HAL_ADC_PollForConversion(&mozzi_hal_hadc, 0) == HAL_OK) {
            _mozzi_adc_last_reading = (uint16_t)HAL_ADC_GetValue(&mozzi_hal_hadc);
            _mozzi_adc_complete = 1;
        }
    }
    return _mozzi_adc_complete;
}

uint8_t mozziHAL_pinToADCChannel(uint8_t pin) {
    /* On STM32, ADC channels are typically numbered 0-15.
     * The mapping from GPIO pin to ADC channel is device-specific.
     * A simple identity mapping works for many cases where the user
     * specifies the channel number directly. */
    return pin;
}

#endif /* MOZZI_HAL_ANALOG_READ_NONE */

/* ================================================================
 *  Time
 * ================================================================ */

uint32_t mozziHAL_micros(void) {
    /* Use SysTick-based microsecond approximation.
     * HAL_GetTick() returns milliseconds. For microsecond precision,
     * we combine the ms counter with the SysTick current value. */
    uint32_t ms = HAL_GetTick();
    uint32_t systick_val = SysTick->VAL;
    uint32_t systick_load = SysTick->LOAD + 1;
    /* SysTick counts down from LOAD to 0 */
    uint32_t us_fraction = (systick_load - systick_val) * 1000 / systick_load;
    return ms * 1000 + us_fraction;
}

uint32_t mozziHAL_millis(void) {
    return HAL_GetTick();
}

/* ================================================================
 *  GPIO
 * ================================================================ */

void mozziHAL_pinMode(uint8_t pin, uint8_t mode) {
    /* On STM32, GPIO configuration requires port + pin.
     * This minimal implementation is a placeholder.
     * For real use, configure GPIOs through CubeMX. */
    (void)pin;
    (void)mode;
}

void mozziHAL_digitalWrite(uint8_t pin, uint8_t value) {
    /* Placeholder. For debug pins, configure through CubeMX
     * and use HAL_GPIO_WritePin() directly. */
    (void)pin;
    (void)value;
}

/* ================================================================
 *  Random Seed
 * ================================================================ */

uint32_t mozziHAL_randomSeed(void) {
    /* Try to get entropy from the internal temperature sensor or
     * a floating ADC input. */
    uint32_t seed = 0;

#ifndef MOZZI_HAL_ANALOG_READ_NONE
    /* Read the internal temperature sensor (ADC_CHANNEL_TEMPSENSOR)
     * a few times and XOR the LSBs together */
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
    HAL_ADC_ConfigChannel(&mozzi_hal_hadc, &sConfig);

    for (int i = 0; i < 32; i++) {
        HAL_ADC_Start(&mozzi_hal_hadc);
        if (HAL_ADC_PollForConversion(&mozzi_hal_hadc, 10) == HAL_OK) {
            seed = (seed << 1) | (HAL_ADC_GetValue(&mozzi_hal_hadc) & 1);
        }
    }
    HAL_ADC_Stop(&mozzi_hal_hadc);
#else
    /* No ADC available, use SysTick as weak entropy */
    seed = SysTick->VAL ^ HAL_GetTick();
#endif

    return seed;
}

/* ================================================================
 *  Critical Sections
 * ================================================================ */

uint32_t mozziHAL_interruptsDisable(void) {
    uint32_t primask;
    __asm volatile ("mrs %0, primask" : "=r" (primask));
    __asm volatile ("cpsid i");
    return primask;
}

void mozziHAL_interruptsRestore(uint32_t state) {
    __asm volatile ("msr primask, %0" : : "r" (state));
}
