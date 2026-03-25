/*
 * example_stm32cube_sinewave.cpp
 *
 * Example: Using Mozzi DSP with STM32 CubeIDE (no Arduino).
 *
 * This example generates a 440Hz sine wave using Mozzi's Oscil class,
 * running on bare-metal STM32 via the HAL layer.
 *
 * Setup (CubeIDE):
 *   1. Create a new STM32 project in CubeIDE
 *   2. In CubeMX, enable:
 *      - TIM6 (or another basic timer) for audio rate interrupt
 *      - DAC channel 1 (PA4) for audio output, OR
 *        TIM1 CH1 for PWM output
 *      - (Optional) ADC1 for analog input
 *   3. Add the mozzi_hal/ directory to your project's include paths:
 *      Project Properties -> C/C++ General -> Paths and Symbols -> Includes
 *      Add: ${workspace_loc:/${ProjName}/mozzi_hal}
 *      Also add the Mozzi root for DSP headers (Oscil.h, tables/, etc.)
 *   4. Copy mozzi_hal_stm32cube.c to your Src/ directory
 *   5. Add this file to your Src/ directory
 *   6. In main.c, call mozzi_app_main() after HAL_Init/SystemClock/MX_*_Init
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

/*
 * User configuration — set these BEFORE including any Mozzi headers.
 * Alternatively, define them in your compiler flags or a project header.
 */
#define MOZZI_HAL_PLATFORM        MOZZI_HAL_PLAT_STM32CUBE
#define MOZZI_HAL_AUDIO_RATE      16384
#define MOZZI_HAL_AUDIO_BITS      12      /* 12-bit DAC on most STM32F */
#define MOZZI_HAL_AUDIO_CHANNELS  1
#define MOZZI_HAL_CONTROL_RATE    64
#define MOZZI_HAL_AUDIO_OUTPUT_MODE  MOZZI_HAL_OUTPUT_DAC

/*
 * Timer & DAC configuration (adjust for your board).
 * TIM6 is a basic timer available on most STM32F series.
 */
#define MOZZI_HAL_STM32_AUDIO_TIM      TIM6
#define MOZZI_HAL_STM32_AUDIO_TIM_IRQn TIM6_DAC_IRQn
#define MOZZI_HAL_STM32_DAC_CHANNEL    DAC_CHANNEL_1

/* Include the HAL bridge — this gives us Mozzi's API without Arduino */
#include "mozzi_hal_bridge.h"

/*
 * Include Mozzi DSP components.
 * These headers are platform-independent and work via the HAL bridge.
 * Note: Oscil.h needs MOZZI_AUDIO_RATE defined, which the bridge provides.
 */
// #include "Oscil.h"
// #include "tables/sin2048_int8.h"

/*
 * For this example, we define a minimal sine table inline
 * to avoid external file dependencies during initial testing.
 */
#define SIN_TABLE_SIZE 256
static const int8_t sin_table[SIN_TABLE_SIZE] = {
    0, 3, 6, 9, 12, 15, 18, 21, 24, 27, 30, 33, 36, 39, 42, 45,
    48, 51, 54, 57, 59, 62, 65, 67, 70, 73, 75, 78, 80, 82, 85, 87,
    89, 91, 94, 96, 98, 100, 101, 103, 105, 107, 108, 110, 111, 113, 114, 115,
    116, 118, 119, 120, 121, 121, 122, 123, 123, 124, 124, 125, 125, 125, 125, 125,
    127, 125, 125, 125, 125, 125, 124, 124, 123, 123, 122, 121, 121, 120, 119, 118,
    116, 115, 114, 113, 111, 110, 108, 107, 105, 103, 101, 100, 98, 96, 94, 91,
    89, 87, 85, 82, 80, 78, 75, 73, 70, 67, 65, 62, 59, 57, 54, 51,
    48, 45, 42, 39, 36, 33, 30, 27, 24, 21, 18, 15, 12, 9, 6, 3,
    0, -3, -6, -9, -12, -15, -18, -21, -24, -27, -30, -33, -36, -39, -42, -45,
    -48, -51, -54, -57, -59, -62, -65, -67, -70, -73, -75, -78, -80, -82, -85, -87,
    -89, -91, -94, -96, -98,-100,-101,-103,-105,-107,-108,-110,-111,-113,-114,-115,
   -116,-118,-119,-120,-121,-121,-122,-123,-123,-124,-124,-125,-125,-125,-125,-125,
   -127,-125,-125,-125,-125,-125,-124,-124,-123,-123,-122,-121,-121,-120,-119,-118,
   -116,-115,-114,-113,-111,-110,-108,-107,-105,-103,-101,-100, -98, -96, -94, -91,
    -89, -87, -85, -82, -80, -78, -75, -73, -70, -67, -65, -62, -59, -57, -54, -51,
    -48, -45, -42, -39, -36, -33, -30, -27, -24, -21, -18, -15, -12, -9, -6, -3
};

/* Simple DDS oscillator (no Oscil.h dependency for this example) */
static uint32_t phase_accumulator = 0;
static uint32_t phase_increment = 0;

static void setFrequency(uint16_t freq_hz) {
    /* phase_increment = freq * TABLE_SIZE * 65536 / AUDIO_RATE */
    phase_increment = ((uint32_t)freq_hz * SIN_TABLE_SIZE * 65536UL) / MOZZI_HAL_AUDIO_RATE;
}

/*
 * ============================================================
 *  Mozzi User Functions
 * ============================================================
 */

void updateControl() {
    /* Called at MOZZI_CONTROL_RATE (64 Hz by default).
     * Set oscillator frequency, read sensors, etc. */
    setFrequency(440);
}

AudioOutput updateAudio() {
    /* Called at MOZZI_AUDIO_RATE (16384 Hz).
     * Generate the next audio sample. */
    uint8_t index = (uint8_t)(phase_accumulator >> 16);  /* top 8 bits = table index */
    phase_accumulator += phase_increment;

    int8_t sample = sin_table[index & (SIN_TABLE_SIZE - 1)];

    /* Return scaled to configured bit depth */
    return MonoOutput::from8Bit(sample);
}

/*
 * ============================================================
 *  Entry Point (called from main.c)
 * ============================================================
 *
 *  In your CubeIDE main.c, add:
 *
 *    extern void mozzi_app_main(void);
 *
 *    int main(void) {
 *        HAL_Init();
 *        SystemClock_Config();
 *        MX_GPIO_Init();
 *        MX_DAC_Init();       // or MX_TIM1_Init() for PWM
 *        MX_TIM6_Init();      // audio rate timer
 *        // ... other inits ...
 *
 *        mozzi_app_main();    // never returns
 *    }
 */

extern "C" void mozzi_app_main(void) {
    mozzi_hal_stm32cube_init();
    startMozzi(MOZZI_HAL_CONTROL_RATE);

    while (1) {
        audioHook();
    }
}
