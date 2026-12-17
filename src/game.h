#ifndef GAME_H
#define GAME_H
#include "video.h"
#include "engine.h"

typedef struct {
    Engine e;
    u32 cash,spins,best,jacks[4],routes;
    u16 badges;
    u8 stake,music,sfx,quick,calm,dim,skin,topMult,collection;
    u8 inTrip,station,turns,charm,checkpoint,finished;
    u16 miles;
} Profile;
extern Profile p;
#define g (p.e)
#define LIMIT 9999999ul
extern u8 stage,step,reelStops,scene,skip,loaded,route,notice;
extern u8 price[18];
enum {LOBBY,READY,ROLL,FALL,FLARE,MARK,FORK,HOLD,PICK,COUNT,AWARD,GUIDE,OPTIONS,MENU,LOG,TRIP,RESULT};
enum {CAB,TITLE,PRIZE,CROSS};
void load(void) BANKED;
void save(void) BANKED;
void screen(u8 id);
void clearfx(void);
void eyes(void);
void slab(u8 x,u8 y,u8 tile,u8 rows);
void drops(u8 *cells,u16 mask,u8 tick);
void announce(void) BANKED;
void progress(void) BANKED;
void logos(void) BANKED;
void cabinet(void) BANKED;
void meters(void) BANKED;
void ledger(u32 win) BANKED;
void run(void) BANKED;
void startspin(void) BANKED;
void play(void) BANKED;
void idle(void) BANKED;
void menu(void) BANKED;
void ending(void) BANKED;
void result(void) BANKED;
void voyage(void) BANKED;
void waitkey(void);
void stripline(u8 row);
void center(u8 row,const char *s,u8 color);
void ticker(const char *s);
#endif
