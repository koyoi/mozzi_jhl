/*
 * mozzi_hal_bridge.h
 *
 * Bridge header that connects Mozzi's DSP engine to the HAL layer.
 * Include this instead of Mozzi.h / MozziGuts.h when building
 * Mozzi for a non-Arduino platform via the HAL.
 *
 * This header provides the core Mozzi loop (audioHook, updateControl,
 * updateAudio) using the HAL functions for timer, output, and time.
 *
 * Copyright 2024 Mozzi HAL Contributors
 * Licensed under the GNU Lesser General Public Licence (LGPL) Version 2.1 or later.
 */

#ifndef MOZZI_HAL_BRIDGE_H_
#define MOZZI_HAL_BRIDGE_H_

#include "mozzi_hal.h"
#include "mozzi_hal_types.h"
#include "mozzi_hal_pgmspace.h"

#ifdef __cplusplus

/*
 * ============================================================
 *  Mozzi Configuration Mapping
 * ============================================================
 *  Map HAL config values to Mozzi's internal config names
 *  so that the existing DSP headers (Oscil.h, ADSR.h, etc.)
 *  compile without modification.
 */

#ifndef MOZZI_AUDIO_RATE
#define MOZZI_AUDIO_RATE MOZZI_HAL_AUDIO_RATE
#endif

#ifndef MOZZI_CONTROL_RATE
#define MOZZI_CONTROL_RATE MOZZI_HAL_CONTROL_RATE
#endif

#ifndef MOZZI_AUDIO_BITS
#define MOZZI_AUDIO_BITS MOZZI_HAL_AUDIO_BITS
#endif

#ifndef MOZZI_AUDIO_CHANNELS
#define MOZZI_AUDIO_CHANNELS MOZZI_HAL_AUDIO_CHANNELS
#endif

/* Compatibility defines expected by DSP headers */
#ifndef MOZZI_MONO
#define MOZZI_MONO 1
#endif
#ifndef MOZZI_STEREO
#define MOZZI_STEREO 2
#endif

#ifndef MOZZI_AUDIO_BIAS
#define MOZZI_AUDIO_BIAS ((uint16_t)(1 << (MOZZI_AUDIO_BITS - 1)))
#endif

#ifndef MOZZI_AUDIO_BITS_OPTIMISTIC
#define MOZZI_AUDIO_BITS_OPTIMISTIC MOZZI_AUDIO_BITS
#endif

/* MOZZI_IS macro used throughout Mozzi headers */
#ifndef MOZZI_IS
#define MOZZI_IS_EQUAL(X, V) ((X) == (V))
/* variadic: MOZZI_IS(X, V1) or MOZZI_IS(X, V1, V2) or MOZZI_IS(X, V1, V2, V3) */
#define MOZZI_IS_1(X, V1)         MOZZI_IS_EQUAL(X, V1)
#define MOZZI_IS_2(X, V1, V2)     (MOZZI_IS_EQUAL(X, V1) || MOZZI_IS_EQUAL(X, V2))
#define MOZZI_IS_3(X, V1, V2, V3) (MOZZI_IS_EQUAL(X, V1) || MOZZI_IS_EQUAL(X, V2) || MOZZI_IS_EQUAL(X, V3))

#define MOZZI_IS_GET_OVERLOAD(_1, _2, _3, _4, NAME, ...) NAME
#define MOZZI_IS(X, ...) MOZZI_IS_GET_OVERLOAD(__VA_ARGS__, MOZZI_IS_3, MOZZI_IS_2, MOZZI_IS_1)(X, __VA_ARGS__)
#endif

/*
 * ============================================================
 *  Minimal AudioOutput types
 * ============================================================
 *  Reproduce the MonoOutput/StereoOutput/AudioOutput types
 *  so DSP code compiles standalone.
 */

#define AudioOutputStorage_t int

template<typename T> constexpr AudioOutputStorage_t SCALE_AUDIO(T x, byte bits) {
    return (bits > MOZZI_AUDIO_BITS ? (x) >> (bits - MOZZI_AUDIO_BITS) : (x) << (MOZZI_AUDIO_BITS - bits));
}
template<typename T> constexpr AudioOutputStorage_t SCALE_AUDIO_NEAR(T x, byte bits) {
    return (bits > MOZZI_AUDIO_BITS_OPTIMISTIC ? (x) >> (bits - MOZZI_AUDIO_BITS_OPTIMISTIC) : (x) << (MOZZI_AUDIO_BITS_OPTIMISTIC - bits));
}
template<typename T> constexpr AudioOutputStorage_t CLIP_AUDIO(T x) {
    return constrain((x), (-(AudioOutputStorage_t)MOZZI_AUDIO_BIAS), (AudioOutputStorage_t)(MOZZI_AUDIO_BIAS - 1));
}

struct StereoOutput;

struct MonoOutput {
    MonoOutput() {};
    MonoOutput(AudioOutputStorage_t l) : _l(l) {};
    operator AudioOutputStorage_t() const { return _l; };
    AudioOutputStorage_t l() const { return _l; };
    AudioOutputStorage_t r() const { return _l; };
    MonoOutput& clip() { _l = CLIP_AUDIO(_l); return *this; };
    template<typename T> static inline MonoOutput fromNBit(uint8_t bits, T l) { return MonoOutput(SCALE_AUDIO(l, bits)); }
    static inline MonoOutput from8Bit(int16_t l) { return fromNBit(8, l); }
    static inline MonoOutput from16Bit(int16_t l) { return fromNBit(16, l); }
    template<typename A, typename B> static inline MonoOutput fromAlmostNBit(A bits, B l) { return MonoOutput(SCALE_AUDIO_NEAR(l, bits)); }
private:
    AudioOutputStorage_t _l;
};

struct StereoOutput {
    StereoOutput(AudioOutputStorage_t l, AudioOutputStorage_t r) : _l(l), _r(r) {};
    StereoOutput() {};
    AudioOutputStorage_t l() const { return _l; };
    AudioOutputStorage_t r() const { return _r; };
    StereoOutput& clip() { _l = CLIP_AUDIO(_l); _r = CLIP_AUDIO(_r); return *this; };
    template<typename T> static inline StereoOutput fromNBit(uint8_t bits, T l, T r) { return StereoOutput(SCALE_AUDIO(l, bits), SCALE_AUDIO(r, bits)); }
    static inline StereoOutput from8Bit(int16_t l, int16_t r) { return fromNBit(8, l, r); }
    static inline StereoOutput from16Bit(int16_t l, int16_t r) { return fromNBit(16, l, r); }
    template<typename A, typename B> static inline StereoOutput fromAlmostNBit(A bits, B l, B r) { return StereoOutput(SCALE_AUDIO_NEAR(l, bits), SCALE_AUDIO_NEAR(r, bits)); }
private:
    AudioOutputStorage_t _l;
    AudioOutputStorage_t _r;
};

#if (MOZZI_AUDIO_CHANNELS == MOZZI_STEREO)
typedef StereoOutput AudioOutput;
#else
typedef MonoOutput AudioOutput;
#endif

/*
 * ============================================================
 *  Core Mozzi Loop (HAL-based)
 * ============================================================
 *  User must implement:
 *    void updateControl();
 *    AudioOutput updateAudio();
 */

extern void updateControl();
extern AudioOutput updateAudio();

namespace MozziHALBridge {

static uint16_t _control_timeout = 0;
static uint16_t _control_counter = 0;
static volatile bool _output_ready = true;

/** Called from the audio-rate timer ISR */
static inline void audioOutputISR() {
    _output_ready = true;
}

/** Initialize and start Mozzi via the HAL */
static inline void startMozzi(int control_rate_hz = MOZZI_CONTROL_RATE) {
    _control_timeout = MOZZI_AUDIO_RATE / control_rate_hz - 1;
    _control_counter = 0;

    mozziHAL_audioOutputInit(MOZZI_AUDIO_BITS, MOZZI_AUDIO_CHANNELS);
    mozziHAL_timerStart(MOZZI_AUDIO_RATE, audioOutputISR);
}

/** Stop audio output */
static inline void stopMozzi() {
    mozziHAL_timerStop();
}

/** Call this in your main loop (equivalent to audioHook()) */
static inline void audioHook() {
    if (_output_ready) {
        _output_ready = false;

        /* Advance control loop */
        if (!_control_counter) {
            _control_counter = _control_timeout;
            updateControl();
        } else {
            --_control_counter;
        }

        /* Generate and output audio sample */
        AudioOutput out = updateAudio();

#if (MOZZI_AUDIO_CHANNELS == MOZZI_STEREO)
        mozziHAL_audioOutputWriteStereo((int16_t)out.l(), (int16_t)out.r());
#else
        mozziHAL_audioOutputWrite((int16_t)out);
#endif
    }
}

/** Approximate microseconds since start */
static inline unsigned long mozziMicros() {
    return mozziHAL_micros();
}

} /* namespace MozziHALBridge */

/* Convenience aliases for familiar Mozzi API */
inline void startMozzi(int control_rate_hz = MOZZI_CONTROL_RATE) { MozziHALBridge::startMozzi(control_rate_hz); }
inline void stopMozzi() { MozziHALBridge::stopMozzi(); }
inline void audioHook() { MozziHALBridge::audioHook(); }
inline unsigned long mozziMicros() { return MozziHALBridge::mozziMicros(); }

#endif /* __cplusplus */

#endif /* MOZZI_HAL_BRIDGE_H_ */
