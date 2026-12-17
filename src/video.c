#include "video.h"
u8 frame,keys,hit,late;
static void dma(u8 high,u8 low){
    HDMA1_REG=high;
    HDMA2_REG=low;
    HDMA3_REG=0x18;
    HDMA4_REG=0;
    HDMA5_REG=35;
}
static void present(void){
    dma(0xd0,0);
    VBK_REG=1;
    dma(0xd2,0x40);
    VBK_REG=0;
}
void finish(void){
    vsync();
    present();
    late=LY_REG;
    ++frame;
    u8 prev=keys;
    keys=joypad();
    hit=keys&~prev;
    audio_tick();
}
u16 pending[32];
static const u16 dark[32]={
    4162,4162,4162,4162,4162,4162,4162,4162,
    4162,4162,4162,4162,4162,4162,4162,4162,
    4162,4162,4162,4162,4162,4162,4162,4162,
    4162,4162,4162,4162,4162,4162,4162,4162
};
void plane(void){
    vsync();
    HIDE_SPRITES;
    set_bkg_palette(0,8,dark);
    for(u8 i=0;i<40;i++)hide_sprite(i);
    move_bkg(0,0);
    memset(map,T(' '),576);
    memset(attr,0,576);
}
// Aligned ROM-to-VRAM transfers, at most 88 blocks per blank.
// The LCD stays on. The visible screen is solid midnight during a swap.
void upload(u16 dst,const u8 *tiles,u8 count){
    while(count){
        u8 chunk=count>88?88:count;
        vsync();
        HDMA1_REG=(u16)tiles>>8;
        HDMA2_REG=(u16)tiles;
        HDMA3_REG=(dst>>8)&31;
        HDMA4_REG=dst;
        HDMA5_REG=chunk-1;
        audio_tick();
        tiles+=chunk*16u;
        dst+=chunk*16u;
        count-=chunk;
    }
}
void cabinet_gfx(void){
    u8 old=CURRENT_BANK;
    SWITCH_ROM(4);
    VBK_REG=1;
    upload(0x9000,icons,128);
    upload(0x8800,icons+2048,88);
    VBK_REG=0;
    upload(0x9400,special,64);
    upload(0x8800,special+1024,14);
    upload(0x88e0,faces,50);
    SWITCH_ROM(old);
}
void hardware(void){
    u8 old=CURRENT_BANK;
    SWITCH_ROM(4);
    memcpy(pending,colors,64);
    set_sprite_palette(0,8,colors);
    VBK_REG=1;
    upload(0x8d80,huge,40);
    VBK_REG=0;
    upload(0x8c00,typeface,64);
    upload(0x8000,flecks,sizeof(flecks)/16);
    upload(0x80d0,fire,8);
    SWITCH_ROM(old);
}
void reveal(void){
    vsync();
    present();
    vsync();
    set_bkg_palette(0,8,pending);
    SHOW_BKG;
    SHOW_SPRITES;
    keys=joypad();hit=0;
}
void stamp(u8 x,u8 y,const char *s,u8 c){
    u16 k=POS(x,y);
    while(*s && x++<20){
        map[k]=T(*s++);
        attr[k++]=c;
    }
}
void num(u8 x,u8 y,u32 n,u8 len,u8 color){
    u16 k=POS(x,y)+len;
    do {
        --k;
        map[k]=T('0')+n%10;
        attr[k]=color;
        n/=10;
    } while(--len && n);
    while(len){map[--k]=T(' '); attr[k]=color;--len;}
}
void obj(u8 id,u8 x,u8 y,u8 shape,u8 color){
    set_sprite_tile(id,shape);
    set_sprite_prop(id,color);
    move_sprite(id,x+8,y+16);
}
// strip[0] enters from above. Each tile row reads its own phase and ink.
static const u8 part[24]={0,0,9,9,9,18,18,0,0,0,9,9,9,18,18,0,0,0,9,9,9,18,18,0};
static const u8 start[24]={3,3,3,3,3,2,2,2,2,2,2,2,2,1,1,1,1,1,1,1,1,0,0,0};
static const u8 slot[8]={0,27,54,81,108,135,162,189};
void paint(u8 r,u8 *strip,u8 shift){
    u8 *dst=map+POS(2,4)+3*r;
    u8 row=start[shift],offset=part[shift];
    if(row==3){++strip; row=0;}
    for(u8 i=0;i<9;++i){
        u8 k=slot[*strip]+offset+3*row;
        dst[0]=k;dst[1]=k+1;dst[2]=k+2;
        dst[576]=ink[k];dst[577]=ink[k+1];dst[578]=ink[k+2];
        dst+=32;
        if(++row==3){++strip; row=0;}
    }
}
void board(u8 *cells){
    for(u8 r=0;r<5;++r){
        u8 strip[]={0,cells[0],cells[1],cells[2]};
        paint(r,strip,0);
        cells+=3;
    }
}
void badge(u8 x,u8 y,u8 id){
    u8 t=27*id;
    for(u8 j=0;j<3;++j){
        u16 k=POS(x,y+j);
        for(u8 i=0;i<3;++i){
            map[k]=t;attr[k++]=ink[t++];
        }
    }
}
void centered(u8 x,u8 y,u32 n,u8 span,u8 c){
    u8 len=n<10?1:n<100?2:n<1000?3:n<10000?4:n<100000?5:n<1000000?6:7;
    memset(map+POS(x,y),T(' '),span);
    memset(attr+POS(x,y),c,span);
    num(x+(span-len)/2,y,n,len,c);
}
void slab(u8 x,u8 y,u8 tile,u8 rows){
    for(u8 j=0;j<rows;++j){
        u16 k=POS(x,y+j);
        for(u8 i=0;i<3;++i){
            map[k]=tile;
            attr[k++]=tint[tile++-64];
        }
    }
}
// Place new cells in the order supplied by gravity. Original survivors move
// one symbol for every marked gap beneath them. Clip above the first row.
void drops(u8 *cells,u16 mask,u8 tick){
    static const u8 phase[]={0,0,1,2,3,4,6,8,10,13,17,20,24};
    for(u8 r=0;r<5;++r,cells+=3,mask>>=3){
        if(!(mask&7))continue;
        u8 x=2+r*3,j=3;
        for(u8 y=4;y<13;++y){
            memset(map+POS(x,y),T(' '),3);
            memset(attr+POS(x,y),0,3);
        }
        u8 gap=0;
        for(u8 i=3;i>0;--i){
            if(mask&(1<<(i-1))){++gap;continue;}
            --j;
            u8 up=gap*(24-phase[tick]);
            u8 row=4+3*j-(up+4)/8;
            u8 k=slot[cells[j]]+part[(24-up%24)%24];
            for(u8 v=0;v<3;++v){
                u16 at=POS(x,row+v);
                for(u8 z=0;z<3;++z){map[at]=k;attr[at++]=ink[k++];}
            }
        }
        while(j){
            --j;
            u8 up=gap*(24-phase[tick]);
            i8 row=4+3*j-(up+4)/8;
            u8 k=slot[cells[j]]+part[(24-up%24)%24];
            for(i8 v=0;v<3;++v){
                if(row+v<4){k+=3;continue;}
                u16 at=POS(x,row+v);
                for(u8 z=0;z<3;++z){map[at]=k;attr[at++]=ink[k++];}
            }
        }
    }
}
