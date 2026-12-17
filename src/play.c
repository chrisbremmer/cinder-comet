#pragma bank 10
#include "game.h"
static u8 prior[15],behind[15],spool[5][4],motion[5],stop[5];
static u16 gone;
static u8 live,accelerate;
static u8 rnd;
static u8 glitter(void){
    rnd=rnd*13+17;
    return rnd>>5;
}
static void frameplay(void){
    finish();
    if(hit&J_A)accelerate=1;
    if(!p.dim && !(frame&7))set_bkg_palette_entry(7,2,frame&8?RGB(29,14,6):RGB(21,8,6));
}
static void intro(void){
    stripline(17);
    if(g.bonus==ENG_FREE){
        stamp(1,17,"SKY",2);
        num(5,17,g.used,2,2);
        stamp(7,17,"/",5);num(8,17,g.used+g.left,2,5);
    }else if(g.fall){
        stamp(1,17,"FALL",2);num(6,17,g.fall,1,2);
    }else stamp(1,17,"COMET",5);
    stamp(12,17,"PAY X",0);num(17,17,g.mult,1,0);
}
static void turn(u8 r,u8 incoming){
    u8 *s=spool[r];
    s[3]=s[2];s[2]=s[1];s[1]=s[0];s[0]=incoming;
}
static void roll(void){
    stage=ROLL;reelStops=0;
    audio_fx(FX_SPIN,0);intro();
    u8 j=0;
    for(u8 r=0;r<5;++r){
        motion[r]=0;
        stop[r]=(p.quick?12:30)+r*(p.quick?4:9);
        spool[r][0]=glitter();
        for(u8 i=1;i<4;++i)spool[r][i]=prior[j++];
    }
    for(step=0;reelStops<5;++step){
        for(u8 r=0;r<5;++r){
            if(step<r*2 || step>stop[r]+4)continue;
            i8 delta=stop[r]-step;
            if(delta<=12){
                // Last three symbols are the already evaluated board, bottom first.
                static const u8 ease[]={0,21,18,13,8,2,20,14,7,0,16,8,0};
                if(delta>=0){
                    if(delta==12){
                        spool[r][0]=g.board[r*3+2];
                    }else if(delta==9)turn(r,g.board[r*3+1]);
                    else if(delta==5)turn(r,g.board[r*3]);
                    else if(!delta){
                        turn(r,0);
                        audio_fx(FX_STOP,r);
                    }
                    motion[r]=ease[delta];
                }else{
                    motion[r]=(!p.calm && delta>=-2)?3:0;
                    if(delta==-4)++reelStops;
                }
            }else{
                u8 speed=step-r*2;
                if(speed>6)speed=6+(r&1);
                motion[r]+=speed+2;
                if(motion[r]>=24){ motion[r]-=24; turn(r,glitter()); }
            }
            paint(r,spool[r],motion[r]);
        }
        frameplay();
        if(accelerate || p.calm){
            board(g.board);reelStops=5;
            audio_fx(FX_STOP,4);
            frameplay();
        }
    }
    if(g.count>=3)audio_fx(FX_SCATTER,2);
}
static void blink(void){
    stage=MARK;
    ledger(g.win);
    if(g.win>g.stake)audio_fx(g.fall?FX_MULT:FX_WIN,g.fall);
    u8 n=0;
    u16 mask=g.marks;
    for(u8 i=0;i<15;++i,mask>>=1){
        if(mask&1){
            u8 x=16+(i/3)*24,y=32+(i%3)*24;
            obj(n++,x,y,5,0);
            obj(n++,x+16,y+16,8,0);
        }
    }
    for(step=0;step<(skip?6:29);++step){
        if(!p.dim && !(step&7))set_sprite_palette_entry(0,3,step&8?RGB(31,21,3):RGB(31,31,26));
        frameplay();
        if(accelerate && step>=3)break;
    }
    clearfx();
}
static void fall(void){
    stage=FALL;
    intro();
    audio_fx(FX_DROP,g.fall);
    for(step=0;step<12;++step){
        u16 mask=gone;
        for(u8 i=0;i<15;++i,mask>>=1){
            if(mask&1){
                u8 x=2+(i/3)*3,y=4+(i%3)*3;
                for(u8 j=0;j<3;++j){
                    memset(map+POS(x,y+j),T(' '),3);
                    memset(attr+POS(x,y+j),0,3);
                }
                obj(i,x*8+8,y*8+8-step,step<6?3:1,0);
            }
        }
        frameplay();
        if(skip||accelerate||p.calm)break;
    }
    clearfx();board(g.board);frameplay();
}
static void expand(void){
    stage=FLARE;
    ticker("DRAGON BREATH");
    audio_fx(FX_VOICE,1);
    for(step=0;step<27;++step){
        u8 x=g.dragon*24-8;
        if(step==0||step==9||step==18){
            u8 i=(g.dragon-1)*3+2-step/9;
            prior[i]=6;board(prior);
            if(step)audio_fx(FX_WILD,step/9);
        }
        if(!p.calm)for(u8 i=0;i<9;++i)
            obj(i,x+(glitter()*3),94-step*2-(i*5%24),i%4,1);
        frameplay();
        if(accelerate)break;
    }
    clearfx();board(g.board);intro();frameplay();
}
static void choice(void){
    stage=FORK;
    audio_music(SONG_PICK);
    audio_fx(FX_BONUS,0);
    u8 c=0;
    while(1){
        ticker(c?"< FREIGHT   A GO":"SKY RIDE >  A GO");
        finish();
        if(hit&(J_LEFT|J_RIGHT)){c^=1;audio_fx(FX_MENU,c);}
        if(hit&J_A)break;
    }
    engine_next(&g,c);save();
    audio_music(c?SONG_HOLD:SONG_FREE);
}
static void cargo(void){
    stage=HOLD;
    if(g.marks)audio_fx(FX_LOCK,g.locked);
    for(u8 i=0;i<15;++i){
        u8 x=2+(i/3)*3,y=4+(i%3)*3;
        for(u8 j=0;j<3;++j)stamp(x,y+j,"   ",0);
        if(g.cargo[i]){
            stamp(x,y,"+@+",0);num(x+1,y+1,g.cargo[i],1,2);
            stamp(x,y+2,"===",0);
        }else stamp(x+1,y+1,".",5);
    }
    stripline(17);stamp(1,17,"LOAD",2);num(6,17,g.locked,2,2);
    stamp(10,17,"TRIES",0);num(17,17,g.tries,1,0);
    for(step=0;step<40;++step){
        frameplay();
        if(accelerate || (skip&&step>=12))break;
    }
}
static void pick(void){
    stage=PICK;u8 c=1;
    while(1){
        ticker("PICK  1  2  3");
        obj(0,48+c*24,136,12,0);
        finish();
        if(hit&J_LEFT)c=c?c-1:2;
        if(hit&J_RIGHT)c=c==2?0:c+1;
        if(hit&J_A)break;
    }
    clearfx();
    engine_next(&g,c);
}
static void settle(void){
    p.cash+=g.win;if(p.cash>LIMIT)p.cash=LIMIT;
    if(g.win>p.best)p.best=g.win;
    if(g.tier)++p.jacks[g.tier-1];
    save();
    stage=COUNT;ledger(g.win);
    ticker(g.win>g.stake?"PROFIT":g.win?"STAKE BACK":"A SPIN  DOWN PAYS");
    audio_music(SONG_GAME);
}
void startspin(void) BANKED {
    if(p.cash<p.stake)p.cash=1000;
    p.cash-=p.stake;
    ++p.spins;
    memcpy(prior,g.board,15);
    engine_spin(&g,p.stake,route?p.charm:0);
    save();meters();ledger(0);
    live=1;
}
void play(void) BANKED {
    skip=p.quick;
    if(!live)memcpy(prior,g.board,15);
    live=0;
    while(g.phase!=ENG_DONE){
        accelerate=0;
        if(g.phase==ENG_CHOICE){choice();continue;}
        if(g.phase==ENG_PICK){pick();break;}
        if(g.phase==ENG_HOLD)cargo();
        else{
            if(g.phase==ENG_ROLL)roll();
            else if(g.phase==ENG_FALL)fall();
            else expand();
            if(g.pay)blink();
            if(g.mult>p.topMult)p.topMult=g.mult;
        }
        gone=g.marks;
        memcpy(prior,g.board,15);
        engine_next(&g,0);
        if(g.phase!=ENG_DONE)save();
    }
    settle();
}
