#pragma bank 10
#include "game.h"
static u8 prior[15],spool[5][4],motion[5],stop[5];
static u16 gone;
static u8 live;
u8 accelerate;
static u8 rnd;
static u8 glitter(void){
    rnd=rnd*13+17;
    return rnd>>5;
}
static void frameplay(void){
    finish();
    eyes();
    if(hit&J_A)accelerate=1;
    if(hit&J_B){skip=1;accelerate=1;}
    if(!p.drive.active && !p.skin && !p.dim && !(frame&7))set_bkg_palette_entry(7,2,frame&8?RGB(29,14,6):RGB(21,8,6));
}
static void intro(void){
    if(p.drive.active)meters();
    stripline(17);
    if(g.bonus==ENG_DRIVE){
        stamp(1,17,"NOVA",2);num(6,17,g.used,1,2);stamp(7,17,"/5",5);
    }else if(g.bonus==ENG_FREE){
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
                        if(!p.quick||r)turn(r,g.board[r*3+2]);
                        else spool[r][0]=g.board[2];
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
                // End the lead-in at phase 16 so the next 8px step
                // always crosses the seam in the forward direction.
                static const i8 adjust[]={-11,11,-3,5,5};
                static const u8 fast[]={0,8,4,3,5};
                i8 a=adjust[r];
                if(a<0 && delta<=12-a)--speed;
                else if(a>0 && delta<=12+a)++speed;
                motion[r]+=p.quick?fast[r]:speed+2;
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
    if(hot && !g.bonus && p.drive.earned){
        stripline(17);stamp(1,17,"SCALES +",2);num(9,17,p.drive.earned,2,2);
        num(13,17,p.drive.scales>40?40:p.drive.scales,2,0);stamp(15,17,"/40",5);
        audio_fx(FX_SCALE,p.drive.scales/6);
        for(u8 i=0;i<18 && !accelerate && !skip;++i){
            if(!p.calm){
                u8 n=0;
                for(u8 k=0;k<15;++k)if(g.board[k]==6)
                    obj(n++,24+24*(k/3),40+24*(k%3)-2*i,17+(i>>2)%4,2);
            }
            frameplay();
        }
        clearfx();
    }
    if(g.count>=3){
        audio_fx(FX_SCATTER,2);
        ticker(g.bonus?"SKY TICKETS":"JUNCTION OPEN");
        if(g.bonus){
            stripline(17);stamp(1,17,"SKY TOTAL",2);num(12,17,g.left+g.used,2,0);stamp(14,17,"/10",5);
        }
        for(u8 i=0;i<30;++i){frameplay();if(accelerate)break;}
    }
}
static void blink(void){
    stage=MARK;
    ledger(g.win);
    if(g.win>g.stake && p.cash+g.win<LIMIT)audio_fx(g.fall?FX_MULT:FX_WIN,g.fall);
    if(!skip && !accelerate && !p.calm)trace();
    u8 n=0;
    u16 mask=g.marks;
    for(u8 i=0;i<15;++i,mask>>=1){
        if(!(mask&1)){
            u8 x=2+(i/3)*3,y=4+(i%3)*3;
            for(u8 j=0;j<3;++j){
                for(u8 k=0;k<3;++k){
                    u16 where=POS(x+k,y+j);
                    attr[where]=(attr[where]&8)|5;
                }
            }
        }
        if(mask&1){
            p.collection|=1u<<g.board[i];
            u8 x=16+(i/3)*24,y=32+(i%3)*24;
            obj(n++,x,y,5,0);
            obj(n++,x+16,y+16,8,0);
        }
    }
    for(step=0;step<(skip?6:13);++step){
        if(!p.drive.active && !p.skin && !p.dim && !(step&7))set_sprite_palette_entry(0,3,step&8?RGB(31,21,3):RGB(31,31,26));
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
    clearfx();
    if(!p.calm && gone){
        for(step=0;step<13;step+=skip?3:1){
            drops(g.board,gone,step);
            frameplay();
            if(accelerate)break;
        }
    }
    board(g.board);frameplay();
}
static void expand(void){
    stage=FLARE;
    p.badges|=1;
    ticker("DRAGON BREATH");
    audio_fx(FX_VOICE,1);
    for(step=0;step<27;++step){
        u8 x=g.dragon*24-8;
        if(step==0||step==9||step==18){
            u8 i=(g.dragon-1)*3+2-step/9;
            prior[i]=6;
            u8 top=6-step/9*3;
            slab(2+3*(g.dragon-1),4+top,100+top*3,9-top);
            if(step)audio_fx(FX_WILD,step/9);
        }
        if(!p.calm)for(u8 i=0;i<9;++i)
            obj(i,x+(glitter()*3),94-step*2-(i*5%24),i%4,1);
        frameplay();
        if(accelerate)break;
    }
    clearfx();
    slab(2+3*(g.dragon-1),4,100,9);
    intro();
    for(step=0;step<(skip?6:24);++step){frameplay();if(accelerate)break;}
}
static void choice(void){
    audio_music(SONG_PICK);
    audio_fx(FX_BONUS,0);
    u8 c=0;
    screen(CROSS);reveal();
    stage=FORK;
    while(1){
        center(10,"TICKET JUNCTION",6);
        stamp(1,12,c?"  SKY   ":"* SKY   ",c?2:0);
        stamp(10,12,c?"* FREIGHT":"  FREIGHT",c?0:2);
        stripline(14);stripline(15);
        if(c){
            center(14,g.mod==2?"4 TRIES PER LOCK":"3 TRIES PER LOCK",2);
            center(15,"11+ CORES WIN POT",0);
        }else{
            center(14,g.mod==1?"7 FREE SPINS AT X2":"5 FREE SPINS AT X2",2);
            center(15,"WILDS EXPAND",0);
        }
        ticker("< TRACK >   A GO");
        finish();
        if(hit&(J_LEFT|J_RIGHT)){c^=1;audio_fx(FX_MENU,c);}
        if(hit&J_A)break;
    }
    if(hot)drive_next(&g,&p.drive,c);else engine_next(&g,c);save();
    audio_music(c?SONG_HOLD:SONG_FREE);
    screen(CAB);
    board(prior);
    meters();ledger(g.win-g.pay);
    ticker(c?"NIGHT FREIGHT":"SKY RIDE");
    reveal();
}
static void cargo_cell(u8 i,u8 filled){
    u8 x=2+(i/3)*3,y=4+(i%3)*3;
    slab(x,y,!filled?64:g.cargo[i]>=3?82:73,3);
    if(filled){
        u16 k=POS(x+1,y+1);
        map[k]=T('0'+g.cargo[i]);attr[k]=2;
    }
}
static void cargo(void){
    u16 mask=g.marks;
    for(u8 i=0;i<15;++i,mask>>=1) cargo_cell(i,g.cargo[i] && !(mask&1));
    if(g.marks && g.locked==g.count)ticker("LOCKING TICKETS");
    stage=HOLD;
    audio_fx(FX_SPIN,1);
    for(step=0;step<(skip?6:19);++step){
        if(!p.calm)for(u8 i=0;i<15;++i){
            if(!g.cargo[i] || (g.marks&(1u<<i))){
                obj(i,24+(i/3)*24,32+(i%3)*24+((step*3+i*5)&15),1+(i&1),5);
            }
        }
        frameplay();if(accelerate)break;
    }
    clearfx();
    audio_fx(g.marks?FX_LOCK:FX_STOP,g.marks?g.locked:1);
    mask=g.marks;
    for(u8 i=0;i<15;++i,mask>>=1)if(mask&1)cargo_cell(i,1);
    stripline(17);stamp(1,17,"LOAD",2);num(6,17,g.locked,2,2);
    stamp(10,17,"TRIES",0);num(17,17,g.tries,1,0);
    for(step=0;step<(skip?8:29);++step){
        frameplay();if(accelerate)break;
    }
}
static void pick(void){
    u8 c=1;
    audio_music(SONG_PICK);
    for(u8 j=4;j<13;++j)stripline(j);
    center(4,"CHOOSE A CRATE",0);
    center(5,"EXTRA X1 X2 X3",2);
    for(u8 j=0;j<3;++j)slab(3+j*5,7,91,3);
    ticker("< MOVE >  A OPEN");
    stage=PICK;
    while(1){
        stripline(10);
        stamp(4+c*5,10,"*",0);
        center(12,"SEALED FREIGHT",5);
        finish();
        if(hit&(J_LEFT|J_RIGHT))audio_fx(FX_MENU,c);
        if(hit&J_LEFT)c=c?c-1:2;
        if(hit&J_RIGHT)c=c==2?0:c+1;
        if(hit&J_A)break;
    }
    clearfx();
    if(hot)drive_next(&g,&p.drive,c);else engine_next(&g,c);
}
static void settle(void){
    p.cash+=g.win;if(p.cash>LIMIT)p.cash=LIMIT;
    if(g.win>p.best)p.best=g.win;
    if(g.tier && p.jacks[g.tier-1]!=0xffffffffUL)++p.jacks[g.tier-1];
    tally();
    progress();
    save();
    if(g.bonus==ENG_FREIGHT){
        stage=COUNT;
        audio_fx(FX_PICK,g.pick);
        stripline(4);stripline(5);center(4,"CRATE OPENED",2);
        for(u8 j=0;j<3;++j){
            slab(3+j*5,7,j==g.pick?82:73,3);
            num(4+j*5,8,g.crates[j],1,j==g.pick?2:5);
        }
        stripline(12);
        stamp(2,12,"CORES",0);num(8,12,g.locked,2,0);
        stamp(11,12,"ADD X",2);num(16,12,g.crates[g.pick],1,2);
        u8 sum=0;
        for(u8 i=0;i<15;++i)sum+=g.cargo[i];
        stripline(17);stamp(1,17,"CARGO X",0);num(8,17,sum,2,0);
        if(g.tier)stamp(11,17,"+ POT",2);
        for(step=0;step<(skip?18:64);++step){finish();if(hit&J_A)break;}
    }
    if(g.bonus==ENG_DRIVE && (p.cash==LIMIT || (!p.drive.jackpot && g.win<10u*g.stake)))cabinet();
    board(g.board);
    announce();
}
void startspin(void) BANKED {
    if(p.cash<p.stake)p.cash=1000;
    p.cash-=p.stake;
    if(p.spins!=0xffffffffUL)++p.spins;
    memcpy(prior,g.board,15);
    memset(&p.slip,0,sizeof p.slip);
    if(hot)drive_spin(&g,&p.drive,p.stake);
    else engine_spin(&g,p.stake,route?p.charm:0);
    save();meters();ledger(0);
    live=1;
}
void play(void) BANKED {
    skip=p.quick;
    if(!live){memcpy(prior,g.board,15);gone=0;}
    live=0;
    while(g.phase!=ENG_DONE){
        accelerate=p.quick==2;
        if(g.phase==ENG_CHOICE){choice();continue;}
        if(g.phase==ENG_PICK){pick();break;}
        if(g.phase==ENG_HOLD)cargo();
        else{
            if(route)track();
            if(g.phase==ENG_FALL)++p.slip.tumbles;
            if(g.bonus)p.slip.feature+=g.pay;
            else if(g.fall)p.slip.falls+=g.pay;
            else p.slip.lines+=g.pay;
            if(g.phase==ENG_ROLL)roll();
            else if(g.phase==ENG_FALL)fall();
            else expand();
            if(g.pay)blink();
            if(g.mult>p.topMult)p.topMult=g.mult;
        }
        gone=g.marks;
        memcpy(prior,g.board,15);
        u8 was=p.drive.active;
        if(hot)drive_next(&g,&p.drive,0);
        else engine_next(&g,0);
        if(g.phase!=ENG_DONE)save();
        if(!was && p.drive.active)ignite();
    }
    settle();
    // Sample the last presentation frame before arming the cabinet. An A
    // edge arriving during the save or the skip must never buy a new spin.
    finish();
    hit=0;
}
