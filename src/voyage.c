#pragma bank 15
#include "game.h"
static const char *const ports[]={"GALE GATE","BRASS YARD","PEARL COAST","ASH FORGE","AURORA SPIRE","NIGHT MARKET"};
static const char *const relic[]={"SKY SAIL","MAGNET","FIREBOX","COAL HEART","FIRE BLOOM","GLOW LAMP","LUNA","ROYAL SEAL","RAIL KING","TWIN FANG","COMPASS","DAYSTAR"};
static const char *const perk[]={
    "7 SKY SPINS","4 FREIGHT TRIES","+1X ON EACH FALL",
    "4 COAL +1 MILE","4 FIRE +2 MILES","4 LAMP +1 MILE",
    "4 MOON +2 MILES","3 CROWN +1 MILE","3 TRAIN +2 MILES",
    "DUEL SHOTS +1","START +2 MILES","DUEL HULL +3"
};
static const u8 goals[]={12,14,18,20,22,25};
static void emblem(u8 id,u8 x,u8 y){
    u8 start=id*2;
    for(u8 j=0;j<2;++j,start+=24){
        u16 at=POS(x,y+j);
        map[at]=start;map[at+1]=start+1;
        attr[at]=8+relics_ink[start];
        attr[at+1]=8+relics_ink[start+1];
    }
}
static u8 choose(u8 c,u8 n){
    if(hit&(J_LEFT|J_UP|J_RIGHT|J_DOWN)){
        audio_fx(FX_MENU,c);
        if(hit&(J_LEFT|J_UP))return c?c-1:n-1;
        return c==n-1?0:c+1;
    }
    return c;
}
static void underline(void){
    for(u8 j=8;j<18;++j)stripline(j);
    center(8,"*  ------------  *",0);
}
static void atlasView(void){
    screen(ATLAS);loadRelics();reveal();
}
static void pointer(u8 stop,u8 lower){
    u8 x=20+40*stop,y=12+32*lower;
    obj(0,x,y+8+(p.calm?0:(frame&16)?2:0),9,0);
    obj(1,x-8,y,0,2);obj(2,x+8,y,0,2);
}
void museum(void) BANKED {
    stage=LOG;
    atlasView();
    u8 c=0,count=0;
    for(u8 i=0;i<12;++i)if(p.unlocked&(1u<<i))++count;
    while(1){
        underline();
        stamp(2,9,"RELIC CASE",0);
        num(14,9,count,2,2);stamp(16,9,"/12",2);
        u16 bit=1u<<c;
        if((p.unlocked&bit) || (p.inTrip && has(c)))emblem(c,2,11);else stamp(2,11,"??",5);
        stamp(5,11,relic[c],0);
        stamp(5,12,(p.inTrip && has(c))?"ON BOARD":p.unlocked&bit?"COLLECTED":"LOCKED",p.unlocked&bit?2:5);
        center(14,perk[c],6);
        clearfx();
        if(c<3)center(15,"CHOOSE AT DEPARTURE",5);
        else if(c<9){
            center(15,ports[c-3],5);
            pointer((c-3)/2,(c-3)&1);
        }else{
            stamp(1,15,"CLEAR BOTH AT",5);num(16,15,c-8,1,5);
            pointer(c-9,0);
        }
        ticker("< BROWSE   B BACK >");
        do finish();while(!hit);
        if(hit&(J_B|J_START))return;
        c=hit&J_A?(c+1)%12:choose(c,12);
    }
}
void voyage(void) BANKED {
    audio_music(SONG_QUEST);
    atlasView();stage=TRIP;
    u8 c=0;
    if(!p.inTrip){
        p.station=p.turns=p.charm=p.miles=p.path=p.legacyTrip=0;
        p.active=p.unlocked&0xe00;
        p.inTrip=1;
    }
    if(!p.station || p.legacyTrip){
        underline();
        center(9,"PICK A CHARM",0);
        center(10,"WILD OR TICKET +1",5);
        center(11,"EACH FALL +1 MILE",5);
        while(1){
            stripline(13);stripline(14);stripline(15);
            emblem(c,2,13);stamp(6,13,relic[c],0);
            center(15,perk[c],2);
            ticker("< CHARM >   A TAKE");
            finish();c=choose(c,3);
            if(hit&J_A)break;
        }
        p.active=(p.active&~7u)|(1u<<c);
        p.unlocked|=1u<<c;
        p.charm=c+1;
        audio_fx(FX_RELIC,c);
    }
    p.legacyTrip=0;
    c=0;
    while(1){
        u8 stop=2*p.station+c;
        underline();
        center(9,ports[stop],0);
        stamp(1,10,"GOAL",5);num(6,10,goals[stop],2,2);stamp(9,10,"/ 12 SPINS",5);
        emblem(stop+3,2,12);stamp(5,12,relic[stop+3],0);
        stamp(5,13,c?"+1 DUEL HEAT":"+1 DUEL HULL",6);
        center(15,perk[stop+3],2);
        ticker("< ROUTE >   A BOARD");
        do {pointer(p.station,c);finish();}while(!hit);
        if(hit&J_A){
            p.path|=c<<p.station;
            p.active|=1u<<(stop+3);
            p.target=goals[stop];p.turns=12;p.miles=has(10)?2:0;
            p.finished=0;
            save();return;
        }
        c=choose(c,2);
    }
}
void track(void) BANKED {
    if(g.phase==ENG_ROLL){
        u8 totals[6]={0,0,0,0,0,0};
        for(u8 i=0;i<15;++i){
            u8 id=g.board[i];
            if(id>=6)++p.miles;
            else ++totals[id];
        }
        for(u8 i=0;i<6;++i){
            if(has(i+3) && totals[i]>=(i<4?4:3))p.miles+=1+(i&1);
        }
    }else if(g.phase==ENG_FALL)++p.miles;
    if(p.miles>99)p.miles=99;
}
void progressTrip(void) BANKED {
    if(p.turns)--p.turns;
    if(p.miles>=p.target){
        p.checkpoint=0;
        if(!p.legacyTrip){
            u8 a=3+p.station*2;
            u16 pair=3u<<a;
            p.unlocked|=p.active&pair;
            if((p.unlocked&pair)==pair && !has(9+p.station)){
                p.checkpoint=p.station+9;
                p.active|=1u<<p.checkpoint;
                p.unlocked|=1u<<p.checkpoint;
            }
        }
        ++p.station;p.turns=0;
        if(p.station==3){
            p.hull=6+(has(11)?3:0);p.heat=0;
            for(u8 i=0;i<3;++i){
                if(p.path&(1u<<i))++p.heat;else ++p.hull;
            }
            p.rival=15;p.round=0;p.finished=4;
        }else p.finished=1;
    }else if(!p.turns){
        p.inTrip=0;p.finished=3;p.checkpoint=0;
    }
}
// Blackhorn telegraphs each hit. A normal shot builds heat, a guard
// blocks and charges, and a full blast consumes three heat.
static const u8 strikes[]={1,4,0,3,1,5,0,3};
void encounter(void) BANKED {
    u8 c=0;
    screen(RIVAL);
    audio_music(SONG_DUEL);reveal();
    stage=DUEL;
    while(1){
        u8 threat=strikes[(p.round+p.path)&7];
        u8 force=(c==2?6:c==0?2:0)+(c!=1 && has(9)?1:0);
        for(u8 i=12;i<18;++i)stripline(i);
        stamp(1,12,"BLACKHORN",1);num(11,12,p.rival,2,0);
        stamp(14,12,"HIT",5);num(18,12,threat,1,6);
        stamp(1,13,"HULL",2);num(6,13,p.hull,2,2);
        stamp(9,13,"HEAT",0);num(15,13,p.heat,1,0);stamp(16,13,"/5",5);
        stamp(1,15,"FIRE",c==0?0:5);stamp(7,15,"GUARD",c==1?0:5);stamp(14,15,"BLAST",c==2?0:5);
        stamp(c==0?0:c==1?6:13,15,">",2);
        if(c==1)ticker("BLOCK ALL  +2 HEAT");
        else if(c==2 && p.heat<3)ticker("NEEDS 3 HEAT");
        else{
            stamp(1,17,"HIT",0);num(5,17,force,1,2);
            stamp(7,17,c?"-3 HEAT":"+1 HEAT",5);
            stamp(16,17,"A GO",0);
        }
        do{
            if(!p.calm){
                obj(0,75,21,frame&16?0:11,0);
                obj(1,32,63,frame&32?1:11,1);
                obj(2,119,63,frame&32?1:11,1);
            }
            finish();
        }while(!hit);
        c=choose(c,3);
        if(!(hit&J_A) || (hit&(J_UP|J_DOWN|J_LEFT|J_RIGHT)))continue;
        if(c==2 && p.heat<3){audio_fx(FX_BACK,1);continue;}
        p.rival=p.rival>force?p.rival-force:0;
        if(c!=1 && p.rival)p.hull=p.hull>threat?p.hull-threat:0;
        if(c==2)p.heat-=3;
        else {p.heat+=1+c;if(p.heat>5)p.heat=5;}
        ++p.round;
        if(!p.rival || !p.hull){
            p.inTrip=0;p.finished=p.rival?3:2;
            if(!p.rival){
                if(p.routes!=0xffffffffUL)++p.routes;
                p.badges|=64;
            }
        }
        save();
        audio_fx(c==1?FX_LOCK:c==2?FX_FIRE:FX_WILD,p.round);
        ticker(c==1?"GUARDED":c==2?"STAR BLAST":"FIRE");
        if(!p.calm)for(u8 i=0;i<23;++i){
            for(u8 j=0;j<9;++j){
                u8 t=(i+j)%23;
                obj(j,24+12*j,c==1?40+t*2:82-3*t,13+(t&3),c==1?2:1);
            }
            if(c==2 && i>13)move_bkg(i&1,0);
            finish();if(hit&J_A)break;
        }
        clearfx();move_bkg(0,0);
        if(p.finished!=4)return;
    }
}
void result(void) BANKED {
    route=1;hot=0;p.mode=1;
    if(p.finished==4)encounter();
    audio_music(SONG_QUEST);
    atlasView();stage=RESULT;
    underline();
    center(9,p.finished==1?"STATION REACHED":p.finished==2?"SUMMIT REACHED":p.station==3?"BLACKHORN WON":"OUT OF STEAM",0);
    if(p.checkpoint>=9 && p.checkpoint<12){
        emblem(p.checkpoint,2,11);stamp(5,11,"FORGED",2);
        stamp(5,12,relic[p.checkpoint],0);center(14,perk[p.checkpoint],5);
    }else{
        center(11,p.finished==1?"RELIC ON BOARD":p.finished==2?"ROSE PAINT OPEN":"TRY A NEW ROUTE",2);
        stamp(4,13,"MILES",5);num(10,13,p.miles,2,2);
        stamp(12,13,"/",5);num(13,13,p.target,2,5);
    }
    center(16,"A CONTINUE",5);
    audio_fx(p.finished==3?FX_BACK:FX_UNLOCK,0);
    waitkey();
    p.checkpoint=0;
    if(p.finished==1){p.finished=0;voyage();}
    else {p.finished=0;route=0;stage=LOBBY;save();}
}
