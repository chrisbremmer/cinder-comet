#include "game.h"
Profile p;
const u16 profileSize=sizeof(Profile);
static u8 mouthBase[5],mouthInk[5],lastFace,lastMouth;
static u16 resting;
u8 stage,step,reelStops,scene,skip,loaded,route,notice,hot,grin;
u8 price[18];
void clearfx(void){
    for(u8 i=0;i<40;++i)hide_sprite(i);
}
static void picture(const u8 *tiles,u16 size,const u8 *layout,const u16 *pal){
    u16 count=size>>4;
    memcpy(pending,pal,64);
    memcpy(map,layout,1152);
    if(count<=128){upload(0x9000,tiles,count);return;}
    upload(0x9000,tiles,128);
    upload(0x8800,tiles+2048,count>192?64:count-128);
    if(count<=192)return;
    VBK_REG=1;
    count-=192;
    upload(0x9000,tiles+3072,count>128?128:count);
    if(count>128)upload(0x8800,tiles+5120,count-128);
    VBK_REG=0;
}
#define PLATE(n) picture(n##_pic,sizeof(n##_pic),n##_map,n##_pal)
void screen(u8 id){
    u8 old=CURRENT_BANK;
    plane();
    if(id==CAB && scene!=CAB)cabinet_gfx();
    scene=id;
    if(id==CAB){
        if(p.drive.active){SWITCH_ROM(16);PLATE(overdrive);}
        else {SWITCH_ROM(5);PLATE(cabinet);}
        memcpy(mouthBase,map+POS(7,3),5);
        memcpy(mouthInk,attr+POS(7,3),5);
        lastFace=lastMouth=255;
        resting=0;
    }
    else if(id==TITLE){SWITCH_ROM(6);PLATE(ignition);}
    else if(id==PRIZE){SWITCH_ROM(7);PLATE(jackpot);}
    else if(id==CROSS){SWITCH_ROM(11);PLATE(junction);}
    else if(id==ATLAS){SWITCH_ROM(17);PLATE(atlas);}
    else if(id==RIVAL){SWITCH_ROM(18);PLATE(rival);}
    else if(id==NOVA){SWITCH_ROM(19);PLATE(nova);}
    SWITCH_ROM(old);
    if(id==CAB && !p.drive.active && p.skin>=3){
        const u16 themes[2][5]={
            {RGB(5,5,14),RGB(13,12,29),RGB(23,26,31),RGB(11,7,16),RGB(26,18,31)},
            {RGB(2,10,9),RGB(5,21,16),RGB(21,31,23),RGB(4,12,10),RGB(16,28,20)}
        };
        memcpy(pending+29,themes[p.skin-3],6);
        memcpy(pending+1,themes[p.skin-3]+3,4);
    }else if(id==CAB && !p.drive.active && p.skin){
        pending[4*7+2]=p.skin==1?RGB(7,25,26):RGB(29,8,19);
        pending[4*7+3]=p.skin==1?RGB(24,31,31):RGB(31,22,27);
        pending[4*7+1]=p.skin==1?RGB(4,9,15):RGB(14,3,10);
        pending[4*0+1]=p.skin==1?RGB(6,14,18):RGB(18,4,10);
        pending[4*0+2]=p.skin==1?RGB(14,26,29):RGB(31,14,20);
    }

}
void center(u8 row,const char *s,u8 color){
    u8 len=strlen(s);
    stamp(len>=20?0:(20-len)/2,row,s,color);
}
void stripline(u8 row){
    memset(map+ROW(row),T(' '),20);
    memset(attr+ROW(row),0,20);
}
void ticker(const char *s){
    stripline(17);
    center(17,s,5);
}
void waitkey(void){
    do finish();while(!(hit&(J_A|J_START|J_B)));
}
void main(void){
    if(_cpu!=CGB_TYPE)while(1)vsync();
    cpu_fast();
    SVBK_REG=1;
    audio_init();
    plane();hardware();
    scene=TITLE;
    load();
    engine_table(price);
    audio_mix(p.music,p.sfx);
    #ifdef FIXED_SEED
    if(!loaded){g.rng=FIXED_SEED;loaded=1;}
    #endif
    run();
}
// The OAM atlas, font and 2x digits never move. Expression tiles occupy
// the tail of BG bank zero, and are replaced on each return to the reels.
void pose(u8 face,u8 mouth){
    if(p.calm || scene!=CAB)return;
    if(lastFace!=face){
        lastFace=face;
        u8 base=5*face;
        for(u8 j=0;j<5;++j){
            map[POS(7,2)+j]=142+base+j;
            attr[POS(7,2)+j]=faces_ink[base+j];
        }
    }
    if(lastMouth!=mouth){
        lastMouth=mouth;
        if(mouth){
            u8 base=5*mouth;
            for(u8 j=0;j<5;++j){
                map[POS(7,3)+j]=142+base+j;
                attr[POS(7,3)+j]=faces_ink[base+j];
            }
        }else{
            memcpy(map+POS(7,3),mouthBase,5);
            memcpy(attr+POS(7,3),mouthInk,5);
        }
    }
}
void eyes(void){
    if(p.calm || scene!=CAB)return;
    if(stage!=READY)resting=0;
    if(stage==ROLL){pose(reelStops>4?4:reelStops,0);return;}
    if(stage==FLARE){pose(g.dragon?g.dragon-1:2,9);return;}
    if(grin){--grin;pose(5,7);return;}
    if(stage==READY){
        if(hit)resting=0;
        else if(resting<1700)++resting;
        if(resting==650)audio_fx(FX_YAWN,0);
        if(resting>=650 && resting<710){pose(6,8);return;}
        if(resting>=1100){pose(6,(frame&127)<22?9:0);return;}
    }
    pose((frame&127)<6?6:2,0);
}
void banner(u8 rank){
    u8 old=CURRENT_BANK;
    SWITCH_ROM(20);
    VBK_REG=1;
    upload(0x89c0,ranks+576u*rank,36);
    VBK_REG=0;
    SWITCH_ROM(old);
    u8 i=0;
    for(u8 row=10;row<=11;++row){
        stripline(row);
        for(u8 x=1;x<19;++x){
            map[POS(x,row)]=156+i;
            attr[POS(x,row)]=8+ranks_ink[36*rank+i];
            ++i;
        }
    }
}
void loadRelics(void){
    u8 old=CURRENT_BANK;
    SWITCH_ROM(20);
    VBK_REG=1;
    upload(0x9000,relics,48);
    VBK_REG=0;
    SWITCH_ROM(old);
}
