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
static u16 check(u8 *end){
    u16 v=0xffff;
    u8 *b=&work.format;
    while(b<end){
        v^=(u16)*b++<<8;
        v=(v<<4)^table[v>>12];
        v=(v<<4)^table[v>>12];
    }
    return v;
}
static void readslot(volatile Record *r,u8 slot){
    if(r->seal!=0xa9)return;
    if(r->format==1){
        u8 *bytes=(u8*)&work;
        memset(bytes,0,sizeof work);
        memcpy(bytes,(void*)r,129);
        if(check(bytes+127)!=(bytes[127]|((u16)bytes[128]<<8)))return;
        bytes[127]=bytes[128]=0;
        Profile *q=&work.data;
        q->mode=!!q->e.mod;
        q->slip.legacy=1;
        if(q->inTrip){
            q->target=10+3*q->station;
            q->legacyTrip=1;
            if(q->charm && q->charm<=3)q->unlocked=q->active=1u<<(q->charm-1);
        }
    }else if(r->format==2){
        memcpy(&work,(void*)r,sizeof work);
        if(check((u8*)&work.crc)!=work.crc)return;
    }else return;
    Profile *q=&work.data;
    if(q->mode>2 || q->skin>4 || q->quick>2 || q->station>3 || q->finished>4 ||
        q->charm>3 || q->e.bonus>ENG_DRIVE || q->e.tier>4 || q->drive.scales>54 ||
        q->drive.charge<q->drive.scales || q->drive.charge>10u*q->drive.scales ||
        q->e.dragon>5 || q->drive.active>1 || q->drive.stake>10 || q->drive.falls>15 ||
        (q->drive.active && (!q->drive.stake || q->e.left>4 ||
            q->e.used+q->e.left!=5 || q->e.phase<ENG_ROLL || q->e.phase>ENG_EXPAND || q->mode!=2 || q->e.bonus!=ENG_DRIVE)))return;
    if(q->e.phase && (q->e.stake<1 || q->e.stake>10))return;
    if(q->e.mod>3 || q->e.pick>2 || q->e.fall>3 || q->e.mult>8 ||
        q->cash>LIMIT || q->turns>12 || q->checkpoint>11)return;
    if(q->e.phase==ENG_EXPAND && !q->e.dragon)return;
    if(q->inTrip && q->station==3 && q->finished!=4)return;
    if(q->finished==4 && (!q->rival || !q->hull || q->station!=3 || q->heat>5))return;
    for(u8 j=0;j<15;++j)if(q->e.board[j]>7)return;
    for(u8 j=0;j<4;++j)if(q->recent[j].tier>5)return;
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
    work.format=2;
    work.seq=++seq;
    memcpy(&work.data,&p,sizeof p);
    work.crc=check((u8*)&work.crc);
    ENABLE_RAM_MBC5;
    SWITCH_RAM(0);
    commit(side?FIRST:SECOND);
    commit(side?SECOND:FIRST);
    side^=1;
    DISABLE_RAM_MBC5;
}
