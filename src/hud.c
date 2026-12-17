#pragma bank 9
#include "game.h"
void meters(void) BANKED {
    u8 alt=frame&128;
    stamp(1,1,alt?"MINOR":"GRAND",0);stamp(13,1,alt?"MINI ":"MAJOR",0);
    centered(1,2,g.jp[alt?1:3]*p.stake,5,0);
    centered(13,2,g.jp[alt?0:2]*p.stake,5,0);
}
void ledger(u32 win) BANKED {
    centered(1,15,p.cash,7,0);
    num(9,15,p.stake,2,0);
    centered(12,15,win,7,2);
}
void cabinet(void) BANKED {
    screen(CAB);board(g.board);
    meters();
    if(g.phase && g.phase!=ENG_DONE){
        ledger(g.win-g.pay);
        ticker("RIDE RESUMED");
    }else{
        ledger(g.win);
        ticker("A SPIN  DOWN PAYS");
    }
    reveal();
}

static const char *const names[]={"COAL","FIRE","LAMP","MOON","CROWN","TRAIN"};
static const char *const stops[]={"EMBER PASS","NIGHT MARKET","SOLAR SUMMIT"};
static const char *const charmLabel[]={"SKY SAIL","MAGNET","FIREBOX"};
static const char *const marks[]={"DRAGON BREATH","SKY RIDE","NIGHT FREIGHT","JACKPOT","ALL SIX SYMBOLS","100 SPINS","SUMMIT","X50 WIN"};
static const char *const opts[]={"MUSIC","EFFECTS","QUICK SPIN","LOW MOTION","LOW FLASH","CABINET"};
static const char *const nav[]={"BACK TO REELS","HOW TO PLAY","LOG BOOK","SETTINGS","TITLE"};
static const char *const jpname[]={"MINI","MINOR","MAJOR","GRAND"};
static const char *const skinname[]={"DAWN","FROST","ROSE"};
static void panel(const char *title){
    screen(CAB);
    for(u8 j=4;j<18;++j)stripline(j);
    stamp(1,1,"NIGHT",0);stamp(13,1,"TRAIN",0);
    stamp(1,2,"NO.05",5);stamp(13,2,"LINES",5);
    center(4,title,0);
    center(5,"*  ----------  *",7);
}
static void clean(void){
    for(u8 i=6;i<17;++i)stripline(i);
}
static u8 cycle(u8 c,u8 count){
    if(hit&(J_UP|J_LEFT|J_DOWN|J_RIGHT)){
        audio_fx(FX_MENU,c);
        if(hit&(J_UP|J_LEFT))return c?c-1:count-1;
        return c==count-1?0:c+1;
    }
    return c;
}
static void guide(u8 page){
    stage=GUIDE;
    panel("FIELD GUIDE");
    reveal();
    while(1){
        clean();
        if(page<2){
            u8 k=page*3;
            stamp(5,6,"PAY   3  4  5",2);
            for(u8 i=0;i<3;++i,++k){
                u8 y=8+i*3;
                badge(1,y-1,k);
                stamp(5,y,names[k],0);
                for(u8 j=0;j<3;++j)num(10+3*j,y,price[k*3+j],2,5);
            }
            center(16,"TIMES BET PER LINE",5);
        }else if(page==2){
            center(6,"3+ FROM THE LEFT",2);
            center(7,"ROWS AND BOTH V",0);
            for(u8 i=0;i<5;++i){
                u8 h=i<=2?i:4-i;
                stamp(3+i,9+h,"@",1);
                stamp(12+i,11-h,"@",2);
            }
            center(13,"HITS PAY THEN FALL",5);
            center(14,"+1X PER FALL. MAX 3",5);
            center(16,"FALL 2 WILD CENTER",0);
        }else if(page==3){
            badge(1,6,6);badge(1,10,7);
            stamp(5,6,"WILD MATCHES",0);
            stamp(5,7,"ALL BUT TICKET",5);
            stamp(5,8,"ALL WILD TRAIN",5);
            stamp(5,10,"3+ TICKETS ON",6);
            stamp(5,11,"FIRST BOARD",5);
            stamp(5,12,"OPEN JUNCTION",5);
            center(14,"SKY 5 FREE AT X2",2);
            center(15,"FIRST WILD SPREADS",5);
            center(16,"3+ ADD 2. MAX 10",5);
        }else if(page==4){
            center(6,"FREIGHT",2);
            center(7,"TICKETS LOCK X1",5);
            center(8,"3 TRIES. NEW CORES",5);
            center(9,"RESET THE COUNT",5);
            center(10,"LOCK X1 TO X8 BET",0);
            center(12,"PICK A SEALED BOX",2);
            center(13,"ADD X1 X2 OR X3",0);
            center(15,"11+ WIN JACKPOT",6);
        }else if(page==5){
            stamp(1,6,"LOCKS    NOW   MAX",2);
            const u8 caps[4]={12,25,60,200};
            const u8 needs[4]={11,13,14,15};
            for(u8 j=0;j<4;++j){
                stamp(1,8+j*2,jpname[j],j);
                num(7,8+j*2,needs[j],2,5);
                num(9,8+j*2,g.jp[j]*p.stake,4,0);
                num(15,8+j*2,caps[j]*p.stake,4,5);
            }
            center(16,"TOP TIER ONLY",0);
        }else{
            center(6,"LEFT RIGHT BET",0);
            center(7,"A SPIN OR SKIP",0);
            center(8,"START MENU",0);
            center(9,"SELECT OPTIONS",0);
            center(11,"WIN SHOWS GROSS",2);
            center(12,"PLAY CREDITS ONLY",5);
            center(13,"FREE 1000 IF LOW",5);
            center(14,"BANK MAX 9999999",5);
            center(16,"NO CASH OR PRIZES",6);
        }
        ticker("<    /7    B BACK >");
        num(4,17,page+1,1,0);
        do finish();while(!hit);
        if(hit&(J_B|J_START))return;
        page=(hit&J_A)?(page+1)%7:cycle(page,7);
    }
}
static void options(void){
    stage=OPTIONS;
    panel("SETTINGS");reveal();
    u8 c=0;
    while(1){
        clean();
        u8 *values[]={&p.music,&p.sfx,&p.quick,&p.calm,&p.dim,&p.skin};
        for(u8 i=0;i<6;++i){
            u8 y=i+7;
            stamp(3,y,opts[i],i==c?0:5);
            stamp(14,y,i==5?skinname[p.skin]:*values[i]?"ON":"OFF",2);
        }
        stamp(1,c+7,">",0);
        if(c==5){
            center(14,p.spins>=25||p.routes?"FROST OPEN":"FROST AT 25 SPINS",2);
            center(15,p.routes?"ROSE OPEN":"ROSE AT SUMMIT",6);
        }
        ticker("A CHANGE    B BACK");
        do finish();while(!hit);
        if(hit&(J_B|J_START|J_SELECT)){save();return;}
        if(hit&(J_A|J_LEFT|J_RIGHT)){
            if(c==5){
                p.skin=(p.skin+1)%(p.routes?3:p.spins>=25?2:1);
            }else *values[c]^=1;
            audio_mix(p.music,p.sfx);
            audio_fx(FX_ACCEPT,0);
        }else c=cycle(c,6);
    }
}
static void stats(void){
    stage=LOG;
    u8 page=0;
    panel("LOG BOOK");reveal();
    while(1){
        clean();
        if(page==0){
            stamp(1,6,"SPINS",0);num(9,6,p.spins,10,5);
            stamp(1,7,"TOP WIN",0);num(10,7,p.best,9,5);
            stamp(1,8,"BEST X",0);num(16,8,p.topMult,3,5);
            stamp(1,9,"SUMMITS",0);num(9,9,p.routes,10,5);
            center(11,"JACKPOTS",2);
            for(u8 i=0;i<4;++i){
                stamp(1,i+12,jpname[i],i);
                num(9,i+12,p.jacks[i],10,5);
            }
        }else if(page==1){
            u8 earned=0;
            for(u8 i=0;i<8;++i){
                u8 yes=p.badges&(1u<<i);
                if(yes)++earned;
                stamp(1,i+6,yes?"*":"-",yes?0:5);
                stamp(3,i+6,marks[i],yes?2:5);
            }
            stamp(4,15,"BADGES",0);num(13,15,earned,1,0);stamp(14,15,"/8",0);
        }else{
            center(6,"SOUVENIR CASE",2);
            for(u8 i=0;i<6;++i){
                u8 x=3+(i%3)*5,y=7+(i/3)*4;
                badge(x,y,i);
                if(!(p.collection&(1u<<i))){
                    for(u8 j=0;j<3;++j)memset(attr+POS(x,y+j),13,3);
                }
                stamp(x+1,y+3,p.collection&(1u<<i)?"*":"-",0);
            }
            center(16,"WIN WITH EACH ICON",5);
        }
        ticker("<  PAGE    B BACK >");
        do finish();while(!hit);
        if(hit&(J_B|J_START))return;
        page=hit&J_LEFT?(page? page-1:2):(page+1)%3;
    }
}
void menu(void) BANKED {
    u8 c=0;
    if(hit&J_SELECT)options();
    else if(hit&J_DOWN)guide(0);
    else if(hit&J_UP)guide(3);
    else{
        while(1){
            stage=MENU;
            panel("CONDUCTOR");reveal();
            while(1){
                for(u8 j=0;j<5;++j){
                    stamp(2,6+j*2,c==j?">":" ",0);
                    stamp(4,6+j*2,nav[j],c==j?0:5);
                }
                ticker("A CHOOSE    B BACK");
                finish();c=cycle(c,5);
                if(hit&(J_B|J_START)){c=0;break;}
                if(hit&J_A)break;
            }
            if(!c)break;
            if(c==4){stage=LOBBY;return;}
            if(c==1)guide(0);
            if(c==2)stats();
            if(c==3)options();
        }
    }
    cabinet();
}
void logos(void) BANKED {
    stage=LOBBY;
    screen(TITLE);
    audio_music(SONG_TITLE);
    route=0;
    reveal();
    while(1){
        stamp(5,15,route?"  CLASSIC ":"* CLASSIC ",route?2:0);
        stamp(5,16,p.inTrip?(route?"* RESUME  ":"  RESUME  "):(route?"* VOYAGE  ":"  VOYAGE  "),route?0:2);
        if(!p.calm){
            for(u8 i=0;i<7;++i){
                u8 t=(frame+33*i)&127;
                obj(i,12+21*i+(t>>3),108-t/2,t<32?1:t<58?0:11,i&1);
            }
        }
        finish();
        route=cycle(route,2);
        if(hit&(J_A|J_START)){audio_fx(FX_ACCEPT,1);break;}
    }
    if(!loaded){
        g.rng^=((u32)DIV_REG<<18)^sys_time;
        loaded=1;
    }
}
void voyage(void) BANKED {
    screen(CROSS);audio_music(SONG_QUEST);
    reveal();stage=TRIP;
    if(!p.inTrip){
        p.station=p.turns=p.charm=p.miles=0;
        p.inTrip=1;
    }
    u8 c=0;
    while(1){
        for(u8 i=10;i<18;++i)stripline(i);
        center(10,stops[p.station],0);
        center(11,"12 SPINS PER STOP",0);
        center(12,"TICKET OR WILD +1",2);
        center(13,"EACH FALL +1 MILE",2);
        center(14,"<             >",0);
        center(14,charmLabel[c],0);
        center(15,c==0?"2 MORE FREE SPINS":c==1?"4 FREIGHT TRIES":"+1X ON FALLS",6);
        stamp(2,17,"GOAL",0);num(7,17,10+p.station*3,2,0);
        stamp(11,17,"A RIDE",2);
        finish();
        c=cycle(c,3);
        if(hit&J_A)break;
    }
    p.charm=c+1;p.turns=12;
    p.miles=0;save();
}
void result(void) BANKED {
    screen(CROSS);reveal();stage=RESULT;
    center(11,p.finished==1?"STATION REACHED":p.finished==2?"SUMMIT REACHED":"OUT OF STEAM",0);
    stripline(14);
    stamp(3,14,"MILES",2);num(9,14,p.miles,2,0);
    stamp(11,14,"/",5);num(12,14,10+3*(p.finished==3?p.station:p.station-1),2,5);
    center(13,p.finished==1?"NEXT STOP":p.finished==2?"ROSE PAINT OPEN":"TRY A NEW ROUTE",2);
    center(16,"A CONTINUE",5);
    audio_fx(p.finished==3?FX_BACK:FX_UNLOCK,0);
    waitkey();
    if(p.finished==1){p.finished=0;voyage();}
    else {p.finished=0;route=0;stage=LOBBY;save();}
}
