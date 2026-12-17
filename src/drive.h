#ifndef DRIVE_H
#define DRIVE_H
#include "engine.h"

/* Zero initialize this record in a new profile. Preserve the whole record
 * alongside Engine on every save, including choice and declaration frames. */
#define ENG_DRIVE 3u
#define DRIVE_LIMIT 40u
#define DRIVE_GOAL 7u
#define DRIVE_POT 100u
#define DRIVE_CAP 8u
#define DRIVE_SPINS 5u

typedef struct Drive {
    uint16_t charge;   /* Sum of stake credits behind stored scales. */
    uint8_t scales;    /* Unspent scales. Excess carries to the next meter. */
    uint8_t earned;    /* Scales earned on this paid start. */
    uint8_t active;    /* 1 during the five Overdrive boards, 0 on ENG_DONE. */
    uint8_t falls;     /* Total falls across the five free boards. */
    uint8_t jackpot;   /* 1 on a paid-out secret jackpot. See Engine.prize. */
    uint8_t stake;     /* Mean stake of spent scales rounded down. */
} Drive;

/* Replace engine_spin/engine_next only in Overdrive-enabled play. Base and
 * Junction phases are unchanged. During the feature, bonus is ENG_DRIVE,
 * used=1..5, left=5-used, dragon=5..1 on ENG_ROLL and ENG_EXPAND. */
void drive_spin(Engine *e, Drive *d, uint8_t stake) ENG_BANK;
void drive_next(Engine *e, Drive *d, uint8_t choice) ENG_BANK;
#endif
