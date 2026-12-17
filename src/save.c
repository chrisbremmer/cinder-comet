#pragma bank 8
#include "game.h"
// Inactive slot is invalidated first. Commit byte is always written last.
// A mirror gets the same generation only after the primary is complete.
typedef struct {
    u8 seal,format;
    u16 seq;
    Profile data;
    u16 crc;
} Record;
#define FIRST ((volatile Record*)0xa000)
#define SECOND ((volatile Record*)0xb000)
static Record work;
static u16 seq;
static u8 side;
static const u16 table[16]={0,0x1021,0x2042,0x3063,0x4084,0x50a5,0x60c6,0x70e7,
    0x8108,0x9129,0xa14a,0xb16b,0xc18c,0xd1ad,0xe1ce,0xf1ef};
static u16 check(void){
    u16 v=0xffff;
    u8 *b=&work.format;
    while(b<(u8*)&work.crc){
        v^=(u16)*b++<<8;
        v=(v<<4)^table[v>>12];
        v=(v<<4)^table[v>>12];
    }
    return v;
}
static void readslot(volatile Record *r,u8 slot){
    if(r->seal!=0xa9 || r->format!=1)return;
    memcpy(&work,(void*)r,sizeof work);
    if(check()!=work.crc)return;
    if(loaded && (u16)(work.seq-seq)>=0x8000)return;
    if(work.data.stake<1 || work.data.stake>10 || work.data.e.phase>ENG_DONE)return;
    loaded=1;
    seq=work.seq;
    side=slot;
    memcpy(&p,&work.data,sizeof p);
}
void load(void) BANKED {
    ENABLE_RAM_MBC5;
    SWITCH_RAM(0);
    readslot(FIRST,0);readslot(SECOND,1);
    DISABLE_RAM_MBC5;
    if(!loaded){
        memset(&p,0,sizeof p);
        engine_init(&g,0);
        p.cash=1000;p.stake=p.music=p.sfx=1;
        const u8 opening[15]={5,0,7,1,2,4,6,3,2,7,0,5,4,1,3};
        memcpy(g.board,opening,15);
    }
}
static void commit(volatile Record *r){
    r->seal=0;
    memcpy((void*)&r->format,&work.format,sizeof work-1);
    r->seal=0xa9;
}
void save(void) BANKED {
    work.format=1;
    work.seq=++seq;
    memcpy(&work.data,&p,sizeof p);
    work.crc=check();
    ENABLE_RAM_MBC5;
    SWITCH_RAM(0);
    commit(side?FIRST:SECOND);
    commit(side?SECOND:FIRST);
    side^=1;
    DISABLE_RAM_MBC5;
}
