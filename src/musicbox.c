#pragma bank 22
#include "game.h"

/* Ten records. The label in the brass ring is the cabinet symbol most
 * closely tied to each cue. The ring runs clockwise from twelve o'clock. */
static const u8 label[SONG_COUNT] = {5, 2, 3, 7, 2, 4, 1, 1, 6, 6};
static const u8 glow[SONG_COUNT]  = {0, 2, 3, 6, 3, 0, 1, 1, 4, 2};
static const u8 halo[] = {
    0x7e,0x00,0x7f,0xff,0xff,0x99,0xff,0x18,0x3c,0xc3,0xff,0x00,0x81,0x00,0x00,0x00,
    0x00,0x00,0xe0,0x80,0xf8,0xf0,0xfa,0x3c,0x79,0x86,0xdc,0x23,0xf6,0x09,0x3b,0x04,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0x00,0x00,0xc0,0xa0,0x40,
    0x90,0x60,0xc8,0x30,0x60,0x98,0xbc,0x48,0xfc,0x0c,0xde,0x2c,0x7e,0x04,0x6e,0x16,
    0x6e,0x16,0x2f,0x12,0x3f,0x02,0x3f,0x0e,0x3f,0x0e,0x3f,0x02,0x2f,0x12,0x6c,0x16,
    0x68,0x16,0x7a,0x04,0xd2,0x2c,0xf0,0x0c,0xb4,0x48,0x60,0x98,0xc8,0x30,0x90,0x60,
    0xa0,0x40,0x00,0xc0,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x3b,0x04,0xf6,0x09,0xdc,0x23,0x79,0x86,0xc2,0x3c,0x08,0xf0,0x60,0x80,0x00,0x00,
    0x00,0x00,0x81,0x00,0xff,0x00,0x3c,0xc3,0xff,0x18,0xff,0x99,0xfe,0xff,0x7e,0x00,
    0xdc,0x20,0x6f,0x90,0x3b,0xc4,0x9e,0x61,0x5f,0x3c,0x1f,0x0f,0x07,0x01,0x00,0x00,
    0x05,0x02,0x00,0x03,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x76,0x68,0x7e,0x20,0x7b,0x34,0x3f,0x30,0x3d,0x12,0x06,0x19,0x13,0x0c,0x09,0x06,
    0x36,0x68,0xf4,0x48,0xfc,0x40,0xfc,0x70,0xfc,0x70,0xfc,0x40,0xf4,0x48,0x76,0x68,
    0x09,0x06,0x13,0x0c,0x06,0x19,0x2d,0x12,0x0f,0x30,0x4b,0x34,0x5e,0x20,0x16,0x68,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x03,0x05,0x02,
    0x00,0x00,0x06,0x01,0x10,0x0f,0x43,0x3c,0x9e,0x61,0x3b,0xc4,0x6f,0x90,0xdc,0x20,
};
static const u8 hx[] = {72,80,88,88,88,88,88,80,72,64,56,56,56,56,56,64};
static const u8 hy[] = {40,40,40,48,56,64,72,72,72,72,72,64,56,48,40,40};

/* Four glass slats per tile, filled from the bottom. These OAM patterns
 * are separate from the cabinet flecks, fire and portrait graphics. */
#define DARK 0x3c,0,0,0
#define LIT  0x60,0x7e,0,0
static const u8 glass[] = {
    DARK,DARK,DARK,DARK, DARK,DARK,DARK,LIT, DARK,DARK,LIT,LIT,
    DARK,LIT,LIT,LIT, LIT,LIT,LIT,LIT
};
#undef DARK
#undef LIT

static u8 level[4];

static void lights(void) {
    /* 24 glass tiles and 16 ring tiles. The busiest line contains
     * eight bars and two edges of the ring, the exact OAM limit. */
    set_sprite_data(64,16,halo);
    set_sprite_data(80,5,glass);
    for(u8 i=0;i<16;++i) obj(i,hx[i],hy[i],64+i,0);
    for(u8 i=0;i<4;++i){
        for(u8 j=0;j<3;++j){
            u8 sprite=16+6*i+2*j;
            u8 color=j==2?1:j?0:2;
            obj(sprite,48-8*i,64-8*j,80,color);
            obj(sprite+1,96+8*i,64-8*j,80,color);
        }
    }
}

static void meter(u8 playing){
    static const u8 still[4] = {6,10,8,4};
    for(u8 i=0;i<4;++i){
        /* Pulse 1, lead, wave and steam. Hold peaks over several frames,
         * then lose one slat per update. Audio playback needs no feedback. */
        u8 peak=audio_levels[i];
        audio_levels[i]=0;
        if(i==1){if(peak)peak+=3;}
        else peak+=peak;
        if(!playing)level[i]=0;
        else if(p.calm)level[i]=still[i];
        else if(peak>level[i])level[i]=peak;
        else if(level[i])--level[i];
        u8 v=level[i];
        for(u8 j=0;j<3;++j){
            u8 sprite=16+6*i+2*j;
            u8 tile=80+(v>4?4:v);
            set_sprite_tile(sprite,tile);
            set_sprite_tile(sprite+1,tile);
            v=v>4?v-4:0;
        }
    }
}

static void dial(u8 track,u8 playing){
    char name[16];
    audio_title(track,name);
    stamp(1,1,"TRACK",0);
    stamp(1,2,track==9?"10/10":"0 /10",5);
    if(track<9)num(2,2,track+1,1,5);
    stamp(13,1,playing?"PLAY ":"PAUSE",playing?2:0);
    stamp(13,2,"00:00",5);
    badge(8,6,label[track]);
    stamp(2,11,"               ",0);
    stamp(2+(15-strlen(name))/2,11,name,0);
    for(u8 i=0;i<SONG_COUNT;++i){
        u8 at=i+5;
        map[POS(at,15)]=T(i==track?'*':'-');
        attr[POS(at,15)]=i==track?0:5;
    }
    ticker(playing?"A PAUSE   B BACK":"A PLAY    B BACK");
    for(u8 i=0;i<4;++i)audio_levels[i]=level[i]=0;
    meter(playing);
}

void musicbox(void) BANKED {
    u8 track=0,playing=!!p.music;
    u8 frames=0, seconds=0, minutes=0, index=0;
    stage=JUKEBOX;
    audio_mix(0,0);
    screen(CAB);
    lights();
    center(4,"* JUKEBOX *",0);
    stripline(14);
    stripline(15);
    center(14,"< PREV    NEXT >",5);
    dial(track,playing);
    reveal();
    audio_music(track);
    audio_mix(playing,0);
    while(1){
        finish();
        if(hit&(J_B|J_START))break;
        if(hit&(J_LEFT|J_UP|J_RIGHT|J_DOWN)){
            if(hit&(J_LEFT|J_UP)) track=track?track-1:SONG_COUNT-1;
            else track=(track+1==SONG_COUNT)?0:track+1;
            frames=seconds=minutes=0;
            dial(track,playing);
            audio_music(track);
        }else if(hit&J_A){
            playing^=1;
            audio_mix(playing,0);
            stamp(13,1,playing?"PLAY ":"PAUSE",playing?2:0);
            ticker(playing?"A PAUSE   B BACK":"A PLAY    B BACK");
            meter(playing);
        }
        if(!playing)continue;
        if(!p.calm && !(frame&(p.dim?7:3))){
            meter(1);
            if(!p.dim){
                set_sprite_prop(index,0);
                index=(index+1)&15;
                set_sprite_prop(index,glow[track]);
            }
        }
        if(++frames==60){
            frames=0;
            if(++seconds==60){
                seconds=0;
                if(++minutes==100)minutes=0;
            }
            map[POS(13,2)]=T('0'+minutes/10);
            map[POS(14,2)]=T('0'+minutes%10);
            map[POS(16,2)]=T('0'+seconds/10);
            map[POS(17,2)]=T('0'+seconds%10);
        }
    }
    clearfx();
    audio_music(route?SONG_QUEST:SONG_GAME);
    audio_mix(p.music,p.sfx);
}
