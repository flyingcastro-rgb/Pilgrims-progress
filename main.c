#include <gba.h>
#include <stdlib.h>

#define W 240
#define H 160
#define RGB(r,g,b) ((r)|((g)<<5)|((b)<<10))
#define PIX(x,y,c) ((u16*)VRAM)[(y)*W+(x)]=(c)

static int px=120, py=112, facing=0, talk=0, page=0, gold=12, potions=1;
static void box(int x,int y,int w,int h,u16 c){
    for(int yy=y;yy<y+h;yy++) for(int xx=x;xx<x+w;xx++)
        if(xx>=0&&xx<W&&yy>=0&&yy<H) PIX(xx,yy,c);
}
static void tree(int x,int y){
    box(x+6,y+12,5,10,RGB(17,9,4));
    box(x+1,y+2,15,14,RGB(5,17,7));
    box(x+4,y,9,15,RGB(7,21,8));
    box(x+5,y+4,3,3,RGB(12,25,10));
}
static void building(int x,int y,int w,int h,u16 wall,u16 roof){
    box(x,y+12,w,h-12,wall); box(x-3,y+4,w+6,12,roof);
    box(x+4,y,w-8,6,roof); box(x+w/2-6,y+h-20,12,20,RGB(16,8,4));
    box(x+w/2-4,y+h-18,8,10,RGB(25,15,7));
    box(x+8,y+23,10,11,RGB(5,12,25)); box(x+w-18,y+23,10,11,RGB(5,12,25));
    box(x+9,y+24,8,2,RGB(28,24,13)); box(x+w-17,y+24,8,2,RGB(28,24,13));
}
static void person(int x,int y,u16 clothes){
    box(x+3,y,8,7,RGB(26,17,11)); box(x+2,y+7,10,11,clothes);
    box(x+3,y+18,3,5,RGB(17,9,4)); box(x+8,y+18,3,5,RGB(17,9,4));
}
static void player(void){
    box(px-5,py-8,10,8,RGB(16,9,4));
    box(px-4,py-9,8,7,RGB(27,18,12));
    box(px-5,py-2,10,9,RGB(16,12,8));
    box(px-4,py+7,3,5,RGB(17,9,4)); box(px+1,py+7,3,5,RGB(17,9,4));
    if(facing==0) box(px-1,py-6,2,2,RGB(1,1,1));
    if(facing==1) box(px-1,py-9,2,2,RGB(1,1,1));
    if(facing==2) box(px-4,py-6,2,2,RGB(1,1,1));
    if(facing==3) box(px+2,py-6,2,2,RGB(1,1,1));
}
static void glyphline(int x,int y,const char *s){
    /* Compact 3x5 uppercase font. */
    static const unsigned char g[38][5]={
    {0,0,0,0,0},{6,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},
    {7,4,6,4,7},{7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},
    {1,1,1,5,2},{5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},
    {2,5,5,5,2},{6,5,6,4,4},{2,5,5,3,1},{6,5,6,5,5},{3,4,2,1,6},
    {7,2,2,2,2},{5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},
    {5,5,2,2,2},{7,1,2,4,7},{2,5,5,5,2},{2,6,2,2,7},{6,1,2,4,7},
    {6,1,2,1,6},{5,5,7,1,1},{7,4,6,1,6},{3,4,6,5,2},{7,1,2,2,2},
    {2,5,2,5,2},{6,5,6,5,6},{3,4,2,0,2}};
    const char *alphabet=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?'-:";
    for(int i=0;s[i] && x<228;i++,x+=4){
        char c=s[i]; if(c>='a'&&c<='z') c-=32;
        int n=0; while(alphabet[n]&&alphabet[n]!=c)n++;
        if(n>37)n=0;
        for(int yy=0;yy<5;yy++) for(int xx=0;xx<3;xx++)
            if(g[n][yy]&(1<<(2-xx))) box(x+xx,y+yy,1,1,RGB(31,31,31));
    }
}
static void dialogue(const char *a,const char *b){
    box(4,119,232,37,RGB(1,2,4));
    box(4,119,232,2,RGB(31,31,31)); box(4,154,232,2,RGB(31,31,31));
    box(4,119,2,37,RGB(31,31,31)); box(234,119,2,37,RGB(31,31,31));
    glyphline(10,126,a); glyphline(10,138,b);
}
static void scene(void){
    box(0,0,W,H,RGB(9,20,8));
    for(int y=8;y<160;y+=13) for(int x=(y%2?4:10);x<240;x+=19) box(x,y,2,1,RGB(12,23,9));
    box(0,67,240,93,RGB(23,19,12));
    for(int y=69;y<160;y+=9) for(int x=(y%2?0:8);x<240;x+=17) box(x,y,7,1,RGB(28,23,15));
    building(12,12,62,48,RGB(22,16,10),RGB(27,9,6));
    building(88,7,64,53,RGB(20,15,12),RGB(20,5,5));
    building(166,12,62,48,RGB(19,17,13),RGB(7,13,22));
    box(12,75,43,22,RGB(18,10,5)); box(9,70,49,8,RGB(27,9,6));
    box(183,75,43,22,RGB(18,10,5)); box(180,70,49,8,RGB(5,12,27));
    box(15,80,37,3,RGB(31,24,5)); box(186,80,37,3,RGB(31,24,5));
    tree(2,36); tree(225,36); tree(3,119); tree(222,119);
    box(75,64,3,21,RGB(18,10,5)); box(72,61,9,4,RGB(31,24,5));
    box(160,64,3,21,RGB(18,10,5)); box(157,61,9,4,RGB(31,24,5));
    person(63,88,RGB(10,14,25)); person(172,91,RGB(24,10,7));
    player();
    if(talk){
        if(page==0) dialogue("WELCOME TO MARKET SQUARE.","PRESS A TO CONTINUE.");
        else if(page==1) dialogue("THE CITY IS FULL OF","PEOPLE AND OPPORTUNITY.");
        else if(page==2) dialogue("A POTION COSTS 8 GOLD.","A: BUY   B: LEAVE");
        else dialogue("THANK YOU. COME AGAIN.","PRESS B TO CLOSE.");
    }
}
static int near(int x,int y,int tx,int ty,int r){
    int dx=x-tx,dy=y-ty; return dx*dx+dy*dy<=r*r;
}
int main(void){
    irqInit(); irqEnable(IRQ_VBLANK); SetMode(MODE_3|BG2_ENABLE);
    while(1){
        VBlankIntrWait(); scanKeys();
        u16 down=keysDown(), held=keysHeld();
        if(talk){
            if(down&KEY_A){
                if(page==2){ if(gold>=8){gold-=8;potions++;} page=3; }
                else if(page<2)page++; else talk=0;
            }
            if(down&KEY_B)talk=0;
        }else{
            int speed=(held&KEY_B)?2:1;
            if(held&KEY_UP){py-=speed;facing=1;}
            if(held&KEY_DOWN){py+=speed;facing=0;}
            if(held&KEY_LEFT){px-=speed;facing=2;}
            if(held&KEY_RIGHT){px+=speed;facing=3;}
            if(px<7)px=7;if(px>233)px=233;if(py<65)py=65;if(py>145)py=145;
            if(down&KEY_A){
                if(near(px,py,37,91,24)){talk=1;page=2;}
                else if(near(px,py,205,91,24)){talk=1;page=1;}
                else if(near(px,py,120,112,24)){talk=1;page=0;}
                else if(py<68){talk=1;page=(px<77)?0:1;}
            }
        }
        scene();
    }
}
