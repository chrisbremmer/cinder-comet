#ifndef VIDEO_H
#define VIDEO_H
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include <stdint.h>
#include "art.h"
#include "audio.h"
typedef uint8_t u8;
typedef int8_t i8;
typedef uint16_t u16;
typedef uint32_t u32;
#define ROW(y) ((u16)(y)<<5)
#define POS(x,y) (ROW(y)+(x))
#define T(c) ((u8)((c)+160))
#define map ((u8*)0xd000)
#define attr ((u8*)0xd240)
void plane(void);
void hardware(void);
void upload(u16 dst, const u8 *tiles, u8 count);
void cabinet_gfx(void);
extern u16 pending[32];
void finish(void);
void reveal(void);
void stamp(u8 x,u8 y,const char *s,u8 c);
void num(u8 x,u8 y,u32 n,u8 len,u8 color);
void paint(u8 r,u8 *strip,u8 shift);
void badge(u8 x,u8 y,u8 id);
void centered(u8 x,u8 y,u32 n,u8 span,u8 c);
void board(u8 *cells);
void obj(u8 id,u8 x,u8 y,u8 shape,u8 color);
extern u8 frame,keys,hit,late;
#endif
