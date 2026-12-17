#pragma bank 1
#include "game.h"

static void home(void){
    cabinet();
    audio_music(route?SONG_QUEST:SONG_GAME);
    stage=READY;
}
static void status(void){
    if(p.cash<p.stake)ticker("A REFILL AND SPIN");
    else if(route){
        stripline(17);
        stamp(1,17,"GO",2);num(4,17,p.miles,2,2);
        stamp(6,17,"/",5);num(7,17,10+3*p.station,2,5);
        stamp(11,17,"LEFT",0);num(16,17,p.turns,2,0);
    }else if(notice)ticker("NEW BADGE  START");
    else if(frame&128)ticker("START MENU  <> BET");
    else ticker("A SPIN  DOWN PAYS");
}
void run(void) BANKED {
    if(g.phase && g.phase!=ENG_DONE){
        route=!!g.mod;
        home();
        if(g.bonus)audio_music(g.bonus==ENG_FREE?SONG_FREE:SONG_HOLD);
        play();stage=READY;
    }
    while(1){
        if(p.finished){
            result();
            if(stage!=LOBBY)home();
        }
        if(stage==LOBBY){
            logos();
            if(route && (!p.inTrip || !p.turns))voyage();
            home();
        }
        stage=READY;
        status();
        do{
            finish();
            eyes();
            if(!(frame&127)){meters();notice=0;status();}
            if(!p.skin && !p.dim && !(frame&15))set_bkg_palette_entry(7,2,frame&16?RGB(28,13,6):RGB(20,8,6));
        }while(!hit);
        if(hit&J_A){
            notice=0;
            startspin();play();
            stage=READY;
        }else if(hit&(J_LEFT|J_RIGHT)){
            if(hit&J_LEFT)p.stake=p.stake==1?10:p.stake-1;
            else p.stake=p.stake==10?1:p.stake+1;
            audio_fx(FX_MENU,0);
            ledger(0);meters();save();
        }else if(hit&(J_START|J_DOWN|J_UP|J_SELECT))menu();
    }
}
