#pragma bank 9
#include "game.h"
void meters(void) BANKED {
    if(p.drive.active){
        u8 n=p.drive.falls>DRIVE_GOAL?DRIVE_GOAL:p.drive.falls;
        stamp(1,1,"FALLS",2);
        num(1,2,n,2,0);stamp(3,2,"/7 ",5);
        stamp(13,1,n==7?"NOVA!":"NOVA ",n==7?0:3);
        centered(13,2,DRIVE_POT*p.drive.stake,5,0);
        return;
    }
    u8 alt=frame&128;
    stamp(1,1,alt?"MINOR":"GRAND",0);stamp(13,1,alt?"MINI ":"MAJOR",0);
    centered(1,2,g.jp[alt?1:3]*p.stake,5,0);
    centered(13,2,g.jp[alt?0:2]*p.stake,5,0);
}
void ledger(u32 win) BANKED {
    centered(1,15,p.cash,7,0);
    num(9,15,p.drive.active?p.drive.stake:p.stake,2,0);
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
static const char *const marks[]={"DRAGON BREATH","SKY RIDE","NIGHT FREIGHT","JACKPOT","ALL SIX SYMBOLS","100 SPINS","SUMMIT","X50 WIN"};
static const char *const opts[]={"MUSIC","EFFECTS","SPEED","LOW MOTION","LOW FLASH","CABINET"};
static const char *const nav[]={"BACK TO REELS","HOW TO PLAY","LOG BOOK","SETTINGS","JUKEBOX","RELIC CASE","TITLE"};
static const char *const jpname[]={"MINI","MINOR","MAJOR","GRAND"};
static const char *const skinname[]={"DAWN","FROST","ROSE","NIGHT","JADE"};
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
        }else if(page==6){
            center(6,"OVERDRIVE",2);
            center(7,"PAID WILDS GIVE",5);
            center(8,"1 SCALE EACH",5);
            center(9,"EXCEPT 3+ TICKETS",5);
            center(10,"40 SCALES = 5 FREE",0);
            center(11,"WILD REEL 5 TO 1",2);
            center(12,"+1X PER FALL TO X8",5);
            center(13,"7 FALLS WIN 100X",6);
            center(15,"BET IS MEAN SCALE",0);
            center(16,"COST ROUNDED DOWN",0);
        }else if(page==7){
            center(6,"VOYAGE",2);
            center(7,"CHOOSE A CHARM",0);
            center(8,"PICK 3 BRANCHES",0);
            center(9,"12 SPINS PER STOP",5);
            center(10,"EACH WILD OR TICKET",5);
            center(11,"ON LANDING +1 MILE",5);
            center(12,"EACH FALL +1 MILE",5);
            center(13,"STACK ROUTE RELICS",0);
            center(15,"CLEAR BOTH BRANCHES",2);
            center(16,"TO FORGE A RELIC",2);
        }else{
            center(6,"LEFT RIGHT BET",0);
            center(7,"A SPIN OR SKIP",0);
            center(8,"START MENU",0);
            center(9,"SELECT OPTIONS",0);
            center(10,"B LAST SPIN",0);
            center(11,"WIN SHOWS GROSS",2);
            center(12,"PLAY CREDITS ONLY",5);
            center(13,"FREE 1000 IF LOW",5);
            center(14,"BANK MAX 9999999",5);
            center(16,"NO CASH OR PRIZES",6);
        }
        ticker("<    /9    B BACK >");
        num(4,17,page+1,1,0);
        do finish();while(!hit);
        if(hit&(J_B|J_START))return;
        page=(hit&J_A)?(page+1)%9:cycle(page,9);
    }
}
static u8 openSkin(u8 id){
    if(!id)return 1;
    if(id==1)return p.spins>=25 || p.routes;
    if(id==2)return p.routes>0;
    if(id==3)return p.launches>0;
    return (p.unlocked&0xe00)!=0;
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
            stamp(14,y,i==5?skinname[p.skin]:i==2?(p.quick==2?"TURBO":p.quick?"QUICK":"FULL"):*values[i]?"ON":"OFF",2);
        }
        stamp(1,c+7,">",0);
        if(c==5){
            center(13,openSkin(1)?"FROST OPEN":"FROST AT 25 SPINS",5);
            center(14,openSkin(2)?"ROSE OPEN":"ROSE AT SUMMIT",6);
            center(15,openSkin(3)?"NIGHT OPEN":"NIGHT ON OVERDRIVE",3);
            center(16,openSkin(4)?"JADE OPEN":"JADE ON FORGING",2);
        }
        ticker("A CHANGE    B BACK");
        do finish();while(!hit);
        if(hit&(J_B|J_START|J_SELECT)){save();return;}
        if(hit&(J_A|J_LEFT|J_RIGHT)){
            if(c==5){
                do p.skin=(p.skin+((hit&J_LEFT)?4:1))%5;while(!openSkin(p.skin));
            }else if(c==2){
                p.quick=(p.quick+((hit&J_LEFT)?2:1))%3;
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
        }else if(page==3){
            center(6,"CASCADE RECORDS",2);
            stamp(1,8,"TOTAL",0);num(9,8,p.cascades,10,5);
            stamp(1,9,"BEST PER SPIN",0);num(16,9,p.longest,3,5);
            center(11,"OVERDRIVE",2);
            stamp(1,12,"RIDES",0);num(9,12,p.launches,10,5);
            stamp(1,13,"NOVA",0);num(9,13,p.stars,10,5);
            stamp(1,14,"SCALES",0);num(14,14,p.drive.scales,2,5);stamp(16,14,"/40",5);
            center(16,"SINCE V1.1",5);
        }else if(page==4){
            center(6,"LAST JACKPOTS",2);
            if(!p.recent[0].tier)center(10,"NO ENTRIES YET",5);
            for(u8 i=0;i<4 && p.recent[i].tier;++i){
                Trophy *q=p.recent+i;
                u8 y=7+2*i;
                stamp(2,y,q->tier==5?"NOVA":jpname[q->tier-1],0);num(12,y,q->prize,6,2);
                stamp(2,y+1,"SPIN",5);num(8,y+1,q->spin,10,5);
            }
            center(16,"POT ONLY  V1.1+",5);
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
        page=hit&J_LEFT?(page? page-1:4):(page+1)%5;
    }
}
void menu(void) BANKED {
    u8 c=0;
    if(hit&J_B)receipt();
    else if(hit&J_SELECT)options();
    else if(hit&J_DOWN)guide(0);
    else if(hit&J_UP)guide(hot?6:route?7:3);
    else{
        while(1){
            stage=MENU;
            panel("CONDUCTOR");reveal();
            while(1){
                for(u8 j=0;j<7;++j){
                    stamp(2,7+j,c==j?">":" ",0);
                    stamp(4,7+j,nav[j],c==j?0:5);
                }
                ticker("A CHOOSE    B BACK");
                finish();c=cycle(c,7);
                if(hit&(J_B|J_START)){c=0;break;}
                if(hit&J_A)break;
            }
            if(!c)break;
            if(c==6){stage=LOBBY;return;}
            if(c==4)musicbox();
            if(c==5)museum();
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
    u8 c=0;
    reveal();
    while(1){
        stamp(1,15,c==0?"*CLASSIC":" CLASSIC",c==0?0:5);
        stamp(11,15,p.inTrip?(c==1?"*RESUME":" RESUME"):(c==1?"*VOYAGE":" VOYAGE"),c==1?0:5);
        stamp(5,16,c==2?"*OVERDRIVE":" OVERDRIVE",c==2?0:2);
        if(!p.calm){
            for(u8 i=0;i<7;++i){
                u8 t=(frame+33*i)&127;
                obj(i,12+21*i+(t>>3),108-t/2,t<32?1:t<58?0:11,i&1);
            }
        }
        finish();
        c=cycle(c,3);
        if(hit&(J_A|J_START)){audio_fx(FX_ACCEPT,1);break;}
    }
    route=c==1;hot=c==2;p.mode=c;
    if(!loaded){
        g.rng^=((u32)DIV_REG<<18)^sys_time;
        loaded=1;
    }
}
