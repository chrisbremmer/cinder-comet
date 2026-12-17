#pragma bank 12
#include "game.h"

static const char *const tierTitle[]={"COMET WIN","MINI JACKPOT","MINOR JACKPOT","MAJOR JACKPOT","GRAND JACKPOT"};
static void jumbo(u32 value,u8 c){
    u8 length=value<10?1:value<100?2:value<1000?3:value<10000?4:value<100000?5:6;
    u8 x=10+length;
    for(u8 i=0;i<length;++i){
        u8 glyph=216+(value%10)*4;
        x-=2;
        value/=10;
        for(u8 j=0;j<2;++j){
            u16 k=POS(x,13+j);
            map[k]=glyph++;map[k+1]=glyph++;
            attr[k]=attr[k+1]=8+c;
        }
    }
}
static void shower(u8 t,u8 n){
    if(p.calm)return;
    for(u8 i=0;i<n;++i){
        u8 life=t+i*21;
        u8 x=(i*37+(life>>2))%154;
        u8 y=(life*(1+(i&1)))&127;
        if(y>87 && scene==PRIZE)y=145;
        obj(i,x,y,(life&4)?2:1,i%3?0:4);
    }
}
static void buyout(void){
    u8 gold=g.tier==4;
    u8 color=g.tier==1?2:g.tier==2?3:g.tier==3?1:0;
    u8 len=skip?40:90+18*g.tier;
    if(!p.calm){
        for(u8 i=0;i<9;++i){
            stripline(i);stripline(17-i);
            finish();
            if(hit&J_A)break;
        }
    }
    screen(PRIZE);stage=AWARD;
    center(12,tierTitle[g.tier],color);
    if(g.tier){
        stamp(3,16,"POT",5);num(7,16,g.prize,4,0);
        stamp(12,16,"INCL",5);
    }else center(16,"TOTAL CREDITS",5);
    audio_music(SONG_JACKPOT);audio_fx(g.tier?FX_JACKPOT:FX_BIG,g.tier);
    reveal();
    u32 value=0;
    for(step=0;step<len;++step){
        if(!(step&3)){
            u8 left=(len-step)>>2;
            if(left>7)value+=(g.win-value)/(left-6);
            else value=g.win;
            jumbo(value,color);
            if(step>24 && left>7)audio_fx(FX_COUNT,step>>2);
            if(left==7)audio_fx(FX_VOICE,1);
        }
        shower(step,12+5*g.tier);
        if(!p.calm && gold && step<20)move_bkg((step&2)?1:0,0);
        else move_bkg(0,0);
        if(!p.dim && !(step&15)){
            set_bkg_palette_entry(1,3,step&16?RGB(31,28,17):RGB(31,24,9));
        }
        finish();if(hit&(J_A|J_B|J_START))break;
    }
    move_bkg(0,0);
    jumbo(g.win,color);
    finish();
    cabinet();audio_music(route?SONG_QUEST:SONG_GAME);
}
void announce(void) BANKED {
    stage=COUNT;
    meters();
    if(p.cash==LIMIT){
        ledger(g.win);ticker("BANK AT LIMIT");
        for(step=0;step<35;++step){finish();if(hit&J_A)break;}
        return;
    }
    if(g.tier||g.win>=g.stake*15u){
        buyout();return;
    }
    if(g.win>g.stake){
        u8 big=g.win>=g.stake*6;
        u8 n=skip?8:big?52:24;
        ticker(big?"FULL STEAM!":"NET GAIN");
        audio_fx(big?FX_BIG:FX_WIN,1);
        for(step=0;step<n;++step){
            if(!(step&3)){
                u16 amount=((u16)g.win*(step+4))/n;
                centered(12,15,amount,7,2);
                if(big && step>20)audio_fx(FX_COUNT,step>>2);
            }
            shower(step,big?22:9);
            finish();if(hit&J_A)break;
        }
        clearfx();
    }else if(g.win){
        ticker("STAKE BACK");
        for(step=0;step<(skip?6:25);++step){finish();if(hit&J_A)break;}
    }
    ledger(g.win);
    audio_music(route?SONG_QUEST:SONG_GAME);
}
void progress(void) BANKED {
    u16 before=p.badges;
    if(g.used)p.badges|=2;
    if(g.bonus==ENG_FREIGHT)p.badges|=4;
    if(g.tier)p.badges|=8;
    if((p.collection&63)==63)p.badges|=16;
    if(p.spins>=100)p.badges|=32;
    if(g.win>=g.stake*50u)p.badges|=128;
    if(route){
        if(p.turns)--p.turns;
        if(p.miles>=10+3*p.station){
            ++p.station;p.turns=0;
            if(p.station==3){
                ++p.routes;p.inTrip=0;p.finished=2;
                p.badges|=64;
            }else p.finished=1;
        }else if(!p.turns){
            p.inTrip=0;p.finished=3;
        }
    }
    notice=before!=p.badges;
}
