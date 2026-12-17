#pragma bank 1
#include "game.h"
void run(void) BANKED {
    cabinet();
    audio_music(SONG_GAME);
    if(g.phase && g.phase!=ENG_DONE)play();
    while(1){
        stage=READY;
        finish();
        if(!(frame&127))meters();
        if(hit&J_A){
            if(!loaded){g.rng^=((u32)DIV_REG<<18)^sys_time;loaded=1;}
            startspin();play();
        }
        if(hit&(J_LEFT|J_RIGHT)){
            if(hit&J_LEFT)p.stake=p.stake==1?10:p.stake-1;
            else p.stake=p.stake==10?1:p.stake+1;
            audio_fx(FX_MENU,0);
            ledger(0);meters();save();
        }
        if(hit&J_DOWN){
            ticker("ROWS V AND ^ 3+");
        }
    }
}
