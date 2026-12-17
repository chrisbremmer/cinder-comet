#include "video.h"
void main(void){
    cpu_fast();audio_init();audio_mix(1,1);audio_music(SONG_GAME);
    plane();hardware();cabinet_gfx();stamp(3,1,"CINDER COMET",0);reveal();
    u8 strips[5][4]={{7,4,3,1},{3,4,2,0},{1,2,5,7},{2,4,6,5},{3,2,0,1}};
    u8 shift[5]={0,5,11,17,0};
    while(1){
        for(u8 r=0;r<5;r++){
            shift[r]+=r+4;
            u8 *s=strips[r];
            if(shift[r]>=24){
                shift[r]-=24;
                s[3]=s[2];s[2]=s[1];s[1]=s[0];s[0]=(s[0]+3)&7;
            }
            paint(r,s,shift[r]);
        }
        for(u8 i=0;i<32;i++)obj(i,(i*23+frame)&127,(i*7+frame)&127,i&3,i&7);
        finish();
    }
}
