#ifndef GAME_H
#define GAME_H
#include "video.h"
#include "drive.h"

typedef struct {
    u32 lines,falls,feature;
    u8 tumbles,legacy;
} Slip;
typedef struct {
    u32 spin;
    u16 prize;
    u8 tier;
} Trophy;

typedef struct {
    Engine e;
    u32 cash,spins,best,jacks[4],routes;
    u16 badges;
    u8 stake,music,sfx,quick,calm,dim,skin,topMult,collection;
    u8 inTrip,station,turns,charm,checkpoint,finished;
    u16 miles;
    /* 123-byte schema 1 ends here. Preserve these field offsets. */
    u8 mode;
    Drive drive;
    Slip slip;
    u32 cascades,launches,stars;
    u8 longest;
    Trophy recent[4];
    u16 active,unlocked;
    u8 path,hull,rival,heat,round;
    u16 target;
    u8 legacyTrip;

} Profile;
extern Profile p;
#define g (p.e)
#define LIMIT 9999999ul
extern u8 stage,step,reelStops,scene,skip,loaded,route,notice,hot,grin;
extern u8 price[18];
enum {LOBBY,READY,ROLL,FALL,FLARE,MARK,FORK,HOLD,PICK,COUNT,AWARD,GUIDE,OPTIONS,MENU,LOG,TRIP,RESULT,DUEL,JUKEBOX,IGNITE};
enum {CAB,TITLE,PRIZE,CROSS,ATLAS,RIVAL,NOVA};
void load(void) BANKED;
void save(void) BANKED;
void screen(u8 id);
void clearfx(void);
void eyes(void);
void pose(u8 face,u8 mouth);
void banner(u8 rank);
void loadRelics(void);
void tally(void) BANKED;
void track(void) BANKED;
void progressTrip(void) BANKED;
void receipt(void) BANKED;
void museum(void) BANKED;
void musicbox(void) BANKED;
void encounter(void) BANKED;
void ignite(void) BANKED;
void trace(void) BANKED;
extern u8 accelerate;
#define has(id) (p.active & (1u<<(id)))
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
