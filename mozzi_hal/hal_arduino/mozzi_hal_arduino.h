/*
 * mozzi_hal_arduino.h
 *
 * Arduino framework implementation of the Mozzi HAL.
 * This wraps existing Arduino APIs (timers, analogWrite, analogRead, etc.)
 * to implement the mozzi_hal.h interface.
 *
 * For use in Arduino IDE / PlatformIO projects that already include Arduino.h.
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#ifndef MOZZI_HAL_ARDUINO_H_
#define MOZZI_HAL_ARDUINO_H_

#include <Arduino.h>
#include "../mozzi_hal.h"

/*
 * On Arduino, the existing Mozzi timer/interrupt infrastructure handles
 * audio output. This HAL implementation delegates to that machinery.
 *
 * Platform-specific timer setup is handled per-board:
 *  - AVR: Timer1 / Timer2
 *  - STM32duino: HardwareTimer
 *  - ESP32: hw_timer / I2S
 *  - Teensy: IntervalTimer
 *  - etc.
 */

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Timer ---- */

/*
 * Arduino timer implementation.
 * We store the user callback and use platform-specific timer APIs.
 * For AVR this uses Timer1; for ARM-based Arduinos, HardwareTimer or
 * IntervalTimer; for ESP, hw_timer_t.
 */

#if defined(__AVR__)
  /* AVR: Use Timer1 in CTC mode */
  #include <avr/interrupt.h>

  static void (*_mozzi_hal_timer_cb)(void) = NULL;

  static inline void mozziHAL_timerStart(uint32_t rate_hz, void (*callback)(void)) {
      _mozzi_hal_timer_cb = callback;
      /* Configure Timer1 CTC mode */
      uint16_t ocr = (uint16_t)(F_CPU / rate_hz - 1);
      cli();
      TCCR1A = 0;
      TCCR1B = (1 << WGM12) | (1 << CS10); /* CTC, no prescaler */
      OCR1A = ocr;
      TIMSK1 |= (1 << OCIE1A);
      sei();
  }

  static inline void mozziHAL_timerStop(void) {
      TIMSK1 &= ~(1 << OCIE1A);
      _mozzi_hal_timer_cb = NULL;
  }

  /* ISR defined in .cpp file to avoid multiple definition issues */

#elif defined(ARDUINO_ARCH_STM32) || defined(STM32_CORE_VERSION)
  /* STM32duino: use HardwareTimer */
  /* Implementation in mozzi_hal_arduino.cpp */

#elif defined(ESP32)
  /* ESP32: use hw_timer */
  /* Implementation in mozzi_hal_arduino.cpp */

#elif defined(ESP8266)
  /* ESP8266: use timer1 */
  /* Implementation in mozzi_hal_arduino.cpp */

#else
  /* Generic fallback: implementation in .cpp */
#endif

/* ---- Audio Output ---- */

static inline void mozziHAL_audioOutputInit(uint8_t bits, uint8_t channels) {
    (void)bits;
    (void)channels;
    /* On Arduino, pin setup is done inside startAudio() in the platform impl.
     * This function can be extended for specific pin configuration. */
#ifdef MOZZI_HAL_AUDIO_PIN_1
    pinMode(MOZZI_HAL_AUDIO_PIN_1, OUTPUT);
#endif
#if defined(MOZZI_HAL_AUDIO_PIN_2) && (MOZZI_HAL_AUDIO_CHANNELS > 1)
    pinMode(MOZZI_HAL_AUDIO_PIN_2, OUTPUT);
#endif
}

static inline void mozziHAL_audioOutputWrite(int16_t sample) {
#ifdef MOZZI_HAL_AUDIO_PIN_1
    uint16_t biased = (uint16_t)(sample + (1 << (MOZZI_HAL_AUDIO_BITS - 1)));
    analogWrite(MOZZI_HAL_AUDIO_PIN_1, biased);
#else
    (void)sample;
#endif
}

static inline void mozziHAL_audioOutputWriteStereo(int16_t left, int16_t right) {
    mozziHAL_audioOutputWrite(left);
#if defined(MOZZI_HAL_AUDIO_PIN_2) && (MOZZI_HAL_AUDIO_CHANNELS > 1)
    uint16_t biased = (uint16_t)(right + (1 << (MOZZI_HAL_AUDIO_BITS - 1)));
    analogWrite(MOZZI_HAL_AUDIO_PIN_2, biased);
#else
    (void)right;
#endif
}

/* ---- ADC ---- */

#ifndef MOZZI_HAL_ANALOG_READ_NONE

static inline void mozziHAL_adcInit(int8_t speed) {
    (void)speed;
    /* Arduino's analogRead() handles initialization internally.
     * For faster reads, platform-specific prescaler adjustments
     * can be added here (see original setupFastAnalogRead()). */
}

static inline void mozziHAL_adcStartConversion(uint8_t channel) {
    (void)channel;
    /* Arduino doesn't expose async ADC in a portable way.
     * The original Mozzi code handles this per-platform. */
}

static inline void mozziHAL_adcStartSecondRead(void) {
    /* no-op on generic Arduino */
}

static inline uint16_t mozziHAL_adcGetReading(void) {
    return 0; /* overridden by platform-specific code */
}

static inline uint8_t mozziHAL_adcIsComplete(void) {
    return 1;
}

static inline uint8_t mozziHAL_pinToADCChannel(uint8_t pin) {
    return pin; /* On most Arduino boards, pin == channel for analog pins */
}

#endif /* MOZZI_HAL_ANALOG_READ_NONE */

/* ---- Time ---- */

static inline uint32_t mozziHAL_micros(void) {
    return micros();
}

static inline uint32_t mozziHAL_millis(void) {
    return millis();
}

/* ---- GPIO ---- */

static inline void mozziHAL_pinMode(uint8_t pin, uint8_t mode) {
    pinMode(pin, mode ? OUTPUT : INPUT);
}

static inline void mozziHAL_digitalWrite(uint8_t pin, uint8_t value) {
    digitalWrite(pin, value ? HIGH : LOW);
}

/* ---- Random Seed ---- */

static inline uint32_t mozziHAL_randomSeed(void) {
    /* Use floating analog pin for entropy */
    uint32_t seed = 0;
    for (uint8_t i = 0; i < 32; ++i) {
        seed = (seed << 1) | (analogRead(0) & 1);
    }
    return seed;
}

/* ---- Critical Sections ---- */

static inline uint32_t mozziHAL_interruptsDisable(void) {
#if defined(__AVR__)
    uint8_t sreg = SREG;
    cli();
    return sreg;
#elif defined(__arm__)
    uint32_t primask;
    __asm volatile ("mrs %0, primask" : "=r" (primask));
    __asm volatile ("cpsid i");
    return primask;
#else
    noInterrupts();
    return 0;
#endif
}

static inline void mozziHAL_interruptsRestore(uint32_t state) {
#if defined(__AVR__)
    SREG = (uint8_t)state;
#elif defined(__arm__)
    __asm volatile ("msr primask, %0" : : "r" (state));
#else
    (void)state;
    interrupts();
#endif
}

#ifdef __cplusplus
}
#endif

#endif /* MOZZI_HAL_ARDUINO_H_ */
