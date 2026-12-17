/* Standalone audio regression ROM. The test runner drives the cartridge
 * through these test-only WRAM mailboxes and reads the emulated PCM. */
#include "audio.h"
#include <gb/cgb.h>
volatile uint8_t __at(0xC800) command;
volatile uint8_t __at(0xC801) value;
volatile uint8_t __at(0xC802) step;
volatile uint8_t __at(0xC803) ready;
volatile uint8_t __at(0xC804) update_cost;
volatile uint8_t __at(0xC805) peak_cost;
volatile uint8_t __at(0xC806) song_count;
volatile uint8_t __at(0xC807) fx_count;
uint8_t __at(0xC810) name[17];
void main(void) {
    uint8_t start;
    cpu_fast();
    audio_init();
    ready = 0xA7;
    song_count = SONG_COUNT;
    fx_count = FX_COUNT_MAX;
    while(1) {
        vsync();
        start = DIV_REG;
        switch(command) {
        case 1: audio_mix(value, step); break;
        case 2: audio_music(value); break;
        case 3: audio_fx(value, step); break;
        case 4: peak_cost = 0; break;
        case 5:
            name[16] = 0xA5;
            audio_title(value, (char*)name);
            break;
        }
        command = 0;
        audio_tick();
        update_cost = DIV_REG - start;
        if(update_cost > peak_cost) peak_cost = update_cost;
    }
}
