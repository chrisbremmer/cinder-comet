#pragma bank 14
#include "game.h"
// Display only. A trail joins the centers of each paying prefix. At most
// eight objects are lit on any one scanline, including the leading spark.
static const u8 rows[5][5]={{0,0,0,0,0},{1,1,1,1,1},{2,2,2,2,2},{0,1,2,1,0},{2,1,0,1,2}};
void trace(void) BANKED {
    u8 first=1;
    for(u8 line=0;line<5;++line){
        const u8 *path=rows[line];
        u8 n=0,sym=6;
        while(n<5){
            u8 id=g.board[n*3+path[n]];
            if(id==7)break;
            if(sym==6)sym=id;
            if(id!=6 && id!=sym)break;
            ++n;
        }
        if(n<3)continue;
        if(sym==6)sym=5;
        u16 amount=(u16)price[sym*3+n-3]*g.mult*(p.drive.active?p.drive.stake:g.stake);
        stripline(17);
        stamp(1,17,"LINE",2);num(6,17,line+1,1,2);
        stamp(8,17,"X",0);num(9,17,g.mult,1,0);
        stamp(12,17,"=",5);num(13,17,amount,5,0);
        pose(0,9);
        if(first && g.win>g.stake && p.cash+g.win<LIMIT)audio_fx(FX_FIRE,g.fall);
        u8 count=(n-1)*4;
        u8 xs[26],ys[26];
        for(u8 i=0;i<8;++i){
            xs[i]=72-6*i;ys[i]=24+i*(2+3*path[0]);
        }
        for(u8 i=0;i<count;++i){
            u8 col=i>>2,dy=6*(i&3);
            xs[8+i]=24+6*i;
            ys[8+i]=40+path[col]*(24-dy)+path[col+1]*dy;
        }
        xs[8+count]=24+24*(n-1);ys[8+count]=40+24*path[n-1];
        for(step=first?0:8;step<=count+11;++step){
            u8 head=step>count+8?count+8:step;
            if(step>=8 && !(step&3))pose((step-8)>>2,9);
            for(u8 j=0;j<8 && j<=head;++j){
                u8 at=head-j;
                obj(j,xs[at],ys[at],(j<3?13:17)+((step+j)&3),j<4?1:0);
            }
            finish();
            if(hit&(J_A|J_B)){
                accelerate=1;
                if(hit&J_B)skip=1;
                break;
            }
        }
        clearfx();first=0;
        if(accelerate)break;
    }
}
void ignite(void) BANKED {
    stage=IGNITE;
    audio_music(SONG_OVERDRIVE);
    audio_fx(FX_FIRE,4);
    ticker("40 SCALES  IGNITE");
    for(step=0;step<(skip?6:46);++step){
        pose(2,9);
        if(!p.calm){
            if(step<30)move_bkg((step&2)?1:0,0);
            for(u8 i=0;i<15;++i){
                u8 t=(step+i*7)&31;
                obj(i,16+(i*27)%116,98-2*t,13+((i+t)&3),i&1);
            }
        }
        if(step==0 || step==6 || step==12){
            u8 row=6-step/2;
            slab(8,4+row,100+row*3,9-row);
        }
        finish();if(hit&(J_A|J_B))break;
    }
    move_bkg(0,0);
    screen(CAB);board(g.board);meters();ledger(g.win);
    for(u8 i=0;i<5;++i)slab(2+3*i,4,100,9);
    ticker("DRAGON OVERDRIVE");
    audio_fx(FX_VOICE,3);
    reveal();
    for(step=0;step<(skip?12:84);++step){
        if(step==30)ticker("5 FREE  WILD 5 TO 1");
        if(step==57)ticker("7 FALLS GET X100");
        if(!p.calm){
            pose((step>>3)%5,step<30?9:7);
            for(u8 i=0;i<15;++i){
                u8 t=(step+i*11)&31;
                obj(i,16+(i*27)%116,95-2*t,17+(t&3),i&1?2:3);
            }
        }
        finish();if(hit&(J_A|J_B))break;
    }
    clearfx();
}
