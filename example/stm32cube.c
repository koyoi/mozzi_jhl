// 1. 設定
#define MOZZI_HAL_PLATFORM          MOZZI_HAL_PLAT_STM32CUBE
#define MOZZI_HAL_AUDIO_OUTPUT_MODE MOZZI_HAL_OUTPUT_DAC
#define MOZZI_HAL_AUDIO_BITS        12

// 2. ブリッジをインクルード (Arduino不要)
#include "mozzi_hal_bridge.h"

// 3. Mozzi DSP コンポーネントをそのまま使用
// #include "Oscil.h"
// #include "tables/sin2048_int8.h"

// 4. おなじみの Mozzi API
void updateControl() { /* センサー読み取り等 */ }
AudioOutput updateAudio() { return MonoOutput::from8Bit(sample); }

// 5. main() から呼ぶ
extern "C" void mozzi_app_main(void) {
    mozzi_hal_stm32cube_init();
    startMozzi();
    while (1) { audioHook(); }
}
