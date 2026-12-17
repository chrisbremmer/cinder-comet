#pragma bank 21
#include "game.h"
void tally(void) BANKED {
    if(0xffffffffUL-p.cascades>=p.slip.tumbles)p.cascades+=p.slip.tumbles;
    else p.cascades=0xffffffffUL;
    if(p.slip.tumbles>p.longest)p.longest=p.slip.tumbles;
    if(g.bonus==ENG_DRIVE){
        if(p.launches!=0xffffffffUL)++p.launches;
        if(p.drive.jackpot && p.stars!=0xffffffffUL)++p.stars;
    }
    if(g.prize){
        for(u8 i=3;i;i--)memcpy(p.recent+i,p.recent+i-1,sizeof(Trophy));
        p.recent[0].prize=g.prize;
        p.recent[0].spin=p.spins;
        p.recent[0].tier=g.tier?g.tier:5;
    }
}
static void line(u8 row,const char *label,u32 value,u8 color){
    stamp(1,row,label,color);num(11,row,value,8,color);
}
void receipt(void) BANKED {
    screen(CAB);
    stage=LOG;
    for(u8 i=4;i<18;++i)stripline(i);
    meters();
    center(4,"LAST SPIN",0);
    if(!p.spins)center(9,"NO SPINS YET",5);
    else{
        line(5,"BET",g.stake,5);
        if(p.slip.legacy)center(9,"V1 TOTAL ONLY",5);
        else{
            line(6,"LANDING",p.slip.lines,5);
            line(7,"FALLS",p.slip.falls,5);
            if(g.bonus==ENG_FREIGHT){
                u16 crate=g.stake*g.crates[g.pick];
                line(8,"LOCKS",g.pay-g.prize-crate,2);
                line(9,"CRATE",crate,2);
            }else if(g.bonus){
                line(8,g.bonus==ENG_FREE?"SKY RIDE":"OVERDRIVE",p.slip.feature,2);
                if(g.bonus==ENG_DRIVE)line(9,"FREE BET",p.drive.stake,5);
            }
            if(g.prize)line(10,g.tier?"JACKPOT":"NOVA POT",g.prize,6);
            line(11,"TUMBLES",p.slip.tumbles,5);
        }
        center(12,"------------------",7);
        line(13,"GROSS",g.win,0);
        if(g.win<g.stake)line(14,"NET LOSS",g.stake-g.win,5);
        else if(g.win==g.stake)line(14,"TIE",0,5);
        else line(14,"NET GAIN",g.win-g.stake,2);
        if(p.cash==LIMIT)center(15,"BEFORE BANK CAP",5);
    }
    ticker("B BACK TO REELS");
    reveal();waitkey();
}
