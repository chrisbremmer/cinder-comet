#include "game.h"
Profile p;
u8 stage,step,reelStops,scene,skip,loaded,route,notice;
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
    if(id==CAB){SWITCH_ROM(5);PLATE(cabinet);}
    else if(id==TITLE){SWITCH_ROM(6);PLATE(title);}
    else if(id==PRIZE){SWITCH_ROM(7);PLATE(jackpot);}
    else if(id==CROSS){SWITCH_ROM(11);PLATE(junction);}
    SWITCH_ROM(old);
    if(id==CAB && p.skin){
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
void eyes(void){
    static u8 lid[5],color[5],shut;
    if(p.calm || scene!=CAB)return;
    u8 timing=frame&127;
    if(timing>11){
        if(shut){
            memcpy(map+POS(7,2),lid,5);memcpy(attr+POS(7,2),color,5);
            shut=0;
        }
        return;
    }
    if(!shut){
        memcpy(lid,map+POS(7,2),5);memcpy(color,attr+POS(7,2),5);
        shut=1;
    }
    u8 k=127+5*(timing<6?timing/2:(11-timing)/2);
    for(u8 i=0;i<5;i++){
        map[POS(7,2)+i]=k++;attr[POS(7,2)+i]=4;
    }
}
