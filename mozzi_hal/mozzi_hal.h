/*
 * mozzi_hal.h
 *
 * Hardware Abstraction Layer for Mozzi.
 *
 * This file defines the interface between Mozzi's platform-independent DSP core
 * and the underlying hardware. Each target platform must provide an implementation
 * of these functions.
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#ifndef MOZZI_HAL_H_
#define MOZZI_HAL_H_

#include "mozzi_hal_types.h"
#include "mozzi_hal_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * ============================================================
 *  Timer / Audio Rate Interrupt
 * ============================================================
 *  The HAL must provide a periodic interrupt or callback mechanism
 *  that fires at the configured MOZZI_AUDIO_RATE (e.g. 16384 Hz).
 */

/** Set up and start a periodic timer that calls `callback` at `rate_hz`.
 *  This is used for the audio output ISR. */
void mozziHAL_timerStart(uint32_t rate_hz, void (*callback)(void));

/** Stop the audio-rate timer started by mozziHAL_timerStart(). */
void mozziHAL_timerStop(void);

/*
 * ============================================================
 *  Audio Output
 * ============================================================
 *  The HAL provides a mechanism to output audio samples.
 *  The actual output method (PWM, DAC, I2S, DMA) is platform-specific.
 */

/** Possible audio output modes (selected via MOZZI_HAL_AUDIO_OUTPUT_MODE). */
#define MOZZI_HAL_OUTPUT_PWM         1
#define MOZZI_HAL_OUTPUT_DAC         2
#define MOZZI_HAL_OUTPUT_I2S         3
#define MOZZI_HAL_OUTPUT_EXTERNAL    4

/** Initialize the audio output hardware.
 *  @param bits       Number of output bits (e.g. 8, 10, 12, 16)
 *  @param channels   1 for mono, 2 for stereo */
void mozziHAL_audioOutputInit(uint8_t bits, uint8_t channels);

/** Write one audio sample (mono).
 *  The value is zero-centered and in the range determined by the configured bit depth.
 *  The HAL adds the appropriate bias internally. */
void mozziHAL_audioOutputWrite(int16_t sample);

/** Write one stereo audio sample.
 *  Same conventions as the mono version. */
void mozziHAL_audioOutputWriteStereo(int16_t left, int16_t right);

/*
 * ============================================================
 *  Analog Input (ADC)
 * ============================================================
 *  Optional. Platforms that do not support async ADC can define
 *  MOZZI_HAL_ANALOG_READ_NONE to disable this section.
 */

#ifndef MOZZI_HAL_ANALOG_READ_NONE

/** Initialize the ADC for fast asynchronous reads.
 *  @param speed  0 = fast, 1 = faster, 2 = fastest (platform-dependent) */
void mozziHAL_adcInit(int8_t speed);

/** Start an asynchronous ADC conversion on the specified channel.
 *  @param channel  ADC channel number (platform-specific mapping from pin) */
void mozziHAL_adcStartConversion(uint8_t channel);

/** Start another conversion on the same channel as the last call to
 *  mozziHAL_adcStartConversion(). Used for double-read noise reduction. */
void mozziHAL_adcStartSecondRead(void);

/** Return the result of the most recent completed ADC conversion. */
uint16_t mozziHAL_adcGetReading(void);

/** Check if the current ADC conversion is complete.
 *  @return non-zero if a result is available */
uint8_t mozziHAL_adcIsComplete(void);

/** Convert a user-facing pin number to an ADC channel number.
 *  On many platforms these are the same; on others (e.g. AVR) they differ. */
uint8_t mozziHAL_pinToADCChannel(uint8_t pin);

#endif /* MOZZI_HAL_ANALOG_READ_NONE */

/*
 * ============================================================
 *  Time
 * ============================================================
 */

/** Return the number of microseconds since system start.
 *  Does not need to be highly precise but should be monotonically increasing. */
uint32_t mozziHAL_micros(void);

/** Return the number of milliseconds since system start. */
uint32_t mozziHAL_millis(void);

/*
 * ============================================================
 *  GPIO (minimal, for debug pins)
 * ============================================================
 */

#define MOZZI_HAL_PIN_OUTPUT  1
#define MOZZI_HAL_PIN_INPUT   0

/** Set the mode of a GPIO pin. */
void mozziHAL_pinMode(uint8_t pin, uint8_t mode);

/** Write a digital value to a GPIO pin (0 = LOW, non-zero = HIGH). */
void mozziHAL_digitalWrite(uint8_t pin, uint8_t value);

/*
 * ============================================================
 *  Random Seed
 * ============================================================
 */

/** Provide a hardware-derived random seed value.
 *  Used by Mozzi's internal PRNG. If no hardware entropy source is available,
 *  return a fixed value (random sequences will be the same each boot). */
uint32_t mozziHAL_randomSeed(void);

/*
 * ============================================================
 *  Critical Sections
 * ============================================================
 */

/** Disable interrupts and return the previous interrupt state. */
uint32_t mozziHAL_interruptsDisable(void);

/** Restore the interrupt state saved by mozziHAL_interruptsDisable(). */
void mozziHAL_interruptsRestore(uint32_t state);

#ifdef __cplusplus
}
#endif

#endif /* MOZZI_HAL_H_ */
