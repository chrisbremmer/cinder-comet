#pragma bank 9
#include "game.h"
void meters(void) BANKED {
    u8 alt=frame&128;
    stamp(1,1,alt?"MINOR":"GRAND",0);stamp(13,1,alt?"MINI ":"MAJOR",0);
    num(1,2,g.jp[alt?1:3]*p.stake,5,0);
    num(13,2,g.jp[alt?0:2]*p.stake,5,0);
}
void ledger(u32 win) BANKED {
    num(1,15,p.cash,7,0);
    num(9,15,p.stake,2,0);
    num(12,15,win,7,2);
}
void cabinet(void) BANKED {
    screen(CAB);board(g.board);
    meters();ledger(g.win);
    ticker("A SPIN  DOWN PAYS");
    reveal();
}
