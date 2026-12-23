#include <gba.h>
#include <stdlib.h>
#include "christian_sprite.h"

#define W 240
#define H 160
#define RGB(r,g,b) ((r)|((g)<<5)|((b)<<10))
#define PIX(x,y,c) frame_buffer[(y)*W+(x)]=(c)

/* Draw off-screen, then transfer the complete frame during VBlank. */
static u16 frame_buffer[W*H] __attribute__((section(".ewram")));

static int px=120, py=112, facing=0, talk=0, page=0, speaker=0, battle=0, choice=0, player_hp=24, enemy_hp=18, battle_msg=0;
static int gold=12, potions=1, last_purchase=0, anim=0, tough_defeated=0, district=0, ledger_quest=0, journal=0, pause_menu=0, pause_choice=0, street_quest=0, weapon_level=0;
static int interior=0, interior_kind=0, return_district=0, return_px=120, return_py=112;
static int menu_page=0, menu_choice=0;

enum { NPC_VENDOR, NPC_TOWNSMAN, NPC_SIGN, NPC_CLERK, NPC_JILL, NPC_BED, NPC_BECKETT, NPC_COLEMAN, NPC_CAMPBELL, NPC_NOAH, NPC_BLACKSMITH, NPC_RESIDENT };

/* Cartridge SRAM save slot. The checksum rejects uninitialized or damaged data. */
#define SAVE_BASE 0x0E000000
#define SAVE_MAGIC 0x50494C47
static void save_game(void){
    volatile u8 *sram=(volatile u8*)SAVE_BASE;
    u8 data[16];
    data[0]='P'; data[1]='P'; data[2]=1;
    data[3]=(u8)px; data[4]=(u8)py; data[5]=(u8)district;
    data[6]=(u8)player_hp; data[7]=(u8)gold; data[8]=(u8)potions;
    data[9]=(u8)tough_defeated; data[10]=(u8)ledger_quest;
    data[11]=(u8)facing; data[12]=(u8)street_quest; data[13]=(u8)weapon_level; data[14]=0;
    u8 sum=0x5A;
    for(int i=0;i<15;i++) sum=(u8)((sum<<1)|(sum>>7)),sum=(u8)(sum+data[i]);
    data[15]=sum;
    for(int i=0;i<16;i++) sram[i]=data[i];
}
static void load_game(void){
    volatile u8 *sram=(volatile u8*)SAVE_BASE;
    u8 data[16],sum=0x5A;
    for(int i=0;i<16;i++) data[i]=sram[i];
    if(data[0]!='P'||data[1]!='P'||data[2]!=1) return;
    for(int i=0;i<15;i++) sum=(u8)((sum<<1)|(sum>>7)),sum=(u8)(sum+data[i]);
    if(sum!=data[15]) return;
    px=data[3]; py=data[4]; district=data[5];
    player_hp=data[6]; gold=data[7]; potions=data[8];
    tough_defeated=data[9]; ledger_quest=data[10]; facing=data[11]; street_quest=data[12]; weapon_level=data[13];
    if(px<7||px>233||py<65||py>145||district>4||player_hp<1||player_hp>24||
       gold>250||potions>99||tough_defeated>1||ledger_quest>3||facing>3||street_quest>2||weapon_level>1){
        px=120;py=112;district=0;player_hp=24;gold=12;potions=1;
        tough_defeated=0;ledger_quest=0;facing=0;street_quest=0;weapon_level=0;
    }
}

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
    /* Compact layered townsperson sprite, 14x24 pixels. */
    u16 skin=RGB(26,17,11), hair=RGB(12,7,4), shade=RGB(3,3,4);
    box(x+2,y+21,11,2,shade);
    box(x+3,y+1,8,7,hair); box(x+2,y+4,10,6,skin);
    box(x+2,y+2,3,4,hair); box(x+9,y+2,3,4,hair);
    box(x+4,y+6,1,1,RGB(1,1,1)); box(x+9,y+6,1,1,RGB(1,1,1));
    box(x+5,y+9,5,2,RGB(18,8,6));
    box(x+1,y+11,12,8,clothes); box(x+3,y+11,8,2,RGB(31,25,16));
    box(x+6,y+13,2,5,RGB(8,8,10));
    box(x,y+12,2,7,skin); box(x+13,y+12,2,7,skin);
    box(x+3,y+19,4,3,RGB(16,10,7)); box(x+8,y+19,4,3,RGB(16,10,7));
    box(x+2,y+22,5,2,RGB(5,5,6)); box(x+8,y+22,5,2,RGB(5,5,6));
}
static void player(void){
    /* Original 24x32 sprite: rows face down, up, left, right; 3 frames each. */
    int frame=(anim>>2)%3;
    int index=facing*3+frame;
    /* Draw at 18x24 on the world map: a better match for 14x24 townspeople. */
    const int draw_w=18, draw_h=24;
    int left=px-draw_w/2, top=py-draw_h+2;
    const char *pixels=christian_frames[index];
    for(int y=0;y<draw_h;y++){
        for(int x=0;x<draw_w;x++){
            int source_x=x*CHRISTIAN_FRAME_W/draw_w;
            int source_y=y*CHRISTIAN_FRAME_H/draw_h;
            char digit=pixels[source_y*CHRISTIAN_FRAME_W+source_x];
            int color_index=(digit>='a')?(digit-'a'+10):(digit-'0');
            int sx=left+x, sy=top+y;
            if(color_index && sx>=0 && sx<W && sy>=0 && sy<H)
                PIX(sx,sy,christian_palette[color_index]);
        }
    }
}
static void glyphline(int x,int y,const char *s){
    static const unsigned char g[45][5]={
    {0,0,0,0,0},{6,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},
    {7,4,6,4,7},{7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},{7,2,2,2,7},
    {1,1,1,5,2},{5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},
    {2,5,5,5,2},{6,5,6,4,4},{2,5,5,3,1},{6,5,6,5,5},{3,4,2,1,6},
    {7,2,2,2,2},{5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},
    {5,5,2,2,2},{7,1,2,4,7},{2,5,5,5,2},{2,6,2,2,7},{6,1,2,4,7},
    {6,1,2,1,6},{5,5,7,1,1},{7,4,6,1,6},{3,4,6,5,2},{7,1,2,2,2},
    {2,5,2,5,2},{6,5,6,5,6},{3,4,2,0,2},{7,1,2,0,2},{7,5,7,4,7},{7,1,3,1,7},{2,5,2,0,2},{0,0,0,0,7},{0,0,0,0,0},{0,0,0,0,0}};
    const char *alphabet=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?'-:>";
    for(int i=0;s[i] && x<228;i++,x+=4){
        char c=s[i]; if(c>='a'&&c<='z') c-=32;
        int n=0; while(alphabet[n]&&alphabet[n]!=c)n++;
        if(n>44)n=0;
        for(int yy=0;yy<5;yy++) for(int xx=0;xx<3;xx++)
            if(g[n][yy]&(1<<(2-xx))) box(x+xx,y+yy,1,1,RGB(31,31,31));
    }
}
static void panel(int x,int y,int w,int h){
    box(x,y,w,h,RGB(1,2,5));
    box(x,y,w,2,RGB(31,31,31)); box(x,y+h-2,w,2,RGB(31,31,31));
    box(x,y,2,h,RGB(31,31,31)); box(x+w-2,y,2,h,RGB(31,31,31));
}
static void portrait(int id){
    u16 coat=(id==NPC_VENDOR)?RGB(9,13,25):(id==NPC_JILL?RGB(22,12,20):RGB(22,9,7));
    u16 hair=(id==NPC_VENDOR)?RGB(15,8,4):(id==NPC_JILL?RGB(22,13,7):RGB(27,18,8));
    box(14,35,66,73,RGB(8,10,16));
    box(18,39,58,65,RGB(17,19,22));
    box(35,48,26,29,hair);
    box(38,53,20,22,RGB(26,17,11));
    box(37,72,22,8,RGB(20,8,6));
    box(30,80,36,22,coat);
    box(39,60,3,3,RGB(1,1,1)); box(53,60,3,3,RGB(1,1,1));
    box(43,70,10,2,RGB(8,3,3));
}
static void interior_scene(void){
    box(0,0,W,H,RGB(8,8,10));
    box(8,8,224,144,RGB(25,20,15)); box(13,13,214,134,RGB(18,15,13));
    box(13,13,214,5,RGB(31,25,17)); box(13,141,214,5,RGB(31,25,17));
    box(18,18,204,118,RGB(21,17,14)); box(24,24,192,106,RGB(23,19,15));
    box(24,24,192,3,RGB(12,9,7)); box(24,24,3,106,RGB(12,9,7)); box(213,24,3,106,RGB(12,9,7));
    /* Bright threshold and open door make the exit unmistakable. */
    box(104,132,32,14,RGB(8,6,5)); box(109,134,22,10,RGB(18,12,8));
    box(112,130,16,2,RGB(31,24,12));
    if(interior_kind==1){
        box(28,42,54,35,RGB(12,10,8)); box(32,46,46,27,RGB(29,22,14));
        box(158,38,48,45,RGB(10,12,15)); box(162,42,40,37,RGB(18,24,27));
        glyphline(31,30,"A MERCHANTS SHOP");
    }else if(interior_kind==2){
        box(31,44,62,38,RGB(13,10,8)); box(35,48,54,30,RGB(28,21,14));
        box(151,44,55,38,RGB(13,10,8)); box(155,48,47,30,RGB(28,21,14));
        glyphline(31,30,"A CITY HOME");
    }else{
        box(35,45,170,30,RGB(12,10,8)); box(39,49,162,22,RGB(28,22,15));
        box(45,91,150,18,RGB(12,9,7)); box(50,94,140,12,RGB(27,20,13));
        glyphline(31,30,"A QUIET ROOM");
    }
    glyphline(78,119,"DOOR TO THE STREET"); player();
}
static void enter_interior(int kind){
    return_district=district; return_px=px; return_py=py;
    interior_kind=kind; interior=1; px=120; py=112; facing=0;
}
static void leave_interior(void){
    interior=0; district=return_district; px=return_px; py=return_py+8; facing=0;
}
static void world_scene(void){
    if(interior){interior_scene();return;}
    if(district==4){
        box(0,0,W,H,RGB(12,16,17)); box(0,0,W,54,RGB(19,20,19)); box(0,54,W,106,RGB(25,21,16));
        for(int y=58;y<160;y+=12) for(int x=(y%2?4:12);x<240;x+=20) box(x,y,5,2,RGB(17,15,13));
        building(10,8,66,48,RGB(23,17,12),RGB(12,12,15)); building(164,8,66,48,RGB(23,17,12),RGB(12,12,15));
        box(78,15,84,70,RGB(10,10,11)); box(85,21,70,58,RGB(23,17,12)); box(92,27,56,45,RGB(13,12,12));
        box(99,36,42,29,RGB(5,5,6)); box(105,45,30,16,RGB(26,9,3)); box(110,48,20,10,RGB(31,17,3)); box(86,76,68,8,RGB(8,8,9));
        box(18,104,44,24,RGB(15,12,10)); box(14,98,52,8,RGB(24,17,11)); box(178,104,44,24,RGB(15,12,10)); box(174,98,52,8,RGB(24,17,11));
        box(28,109,24,12,RGB(25,20,14)); box(188,109,24,12,RGB(25,20,14)); person(120,96,RGB(15,15,18)); player(); return;
    }
    if(district==3){
        box(0,0,W,H,RGB(12,9,7));
        box(7,7,226,146,RGB(23,18,13));
        box(12,12,216,136,RGB(17,14,12));
        box(12,12,216,5,RGB(29,22,15));
        box(12,143,216,5,RGB(29,22,15));
        box(18,18,54,34,RGB(11,17,20));
        box(22,22,46,26,RGB(17,25,27));
        box(24,24,42,2,RGB(28,27,21));
        box(24,42,42,2,RGB(28,27,21));
        box(22,22,2,26,RGB(28,27,21));
        box(66,22,2,26,RGB(28,27,21));
        box(18,60,67,31,RGB(12,8,6));
        box(15,56,73,7,RGB(26,17,11));
        box(22,66,59,20,RGB(20,13,9));
        box(152,18,67,31,RGB(12,8,6));
        box(149,14,73,7,RGB(26,17,11));
        box(156,24,59,20,RGB(20,13,9));
        box(158,70,55,28,RGB(12,8,6));
        box(154,66,63,7,RGB(27,19,12));
        box(164,76,43,16,RGB(20,13,9));
        box(91,18,58,23,RGB(25,19,13));
        box(96,22,48,15,RGB(13,10,8));
        box(112,44,16,18,RGB(8,6,5));
        box(108,42,24,4,RGB(28,22,14));
        person(112,81,RGB(22,12,20));
        person(91,108,RGB(9,15,24));
        person(148,108,RGB(18,12,7));
        person(91,128,RGB(8,19,13));
        person(148,128,RGB(20,10,18));
        player();
        return;
    }
    if(district==2){
        box(0,0,W,H,RGB(12,20,12));
        box(0,0,W,58,RGB(18,25,19));
        box(0,58,W,102,RGB(20,24,15));
        for(int y=61;y<160;y+=12) for(int x=(y%2?4:12);x<240;x+=20) box(x,y,3,2,RGB(12,17,9));
        building(10,8,66,52,RGB(22,18,15),RGB(10,17,12));
        building(164,8,66,52,RGB(24,18,15),RGB(12,14,19));
        box(83,25,74,75,RGB(13,18,12));
        box(78,20,84,10,RGB(8,14,9));
        box(88,30,64,62,RGB(23,18,14));
        box(96,38,48,47,RGB(19,15,12));
        box(108,60,24,32,RGB(13,9,7));
        box(91,34,58,4,RGB(28,23,17));
        box(86,96,68,3,RGB(27,24,16));
        box(18,109,52,3,RGB(25,22,15)); box(170,109,52,3,RGB(25,22,15));
        tree(4,75); tree(219,75);
        box(104,111,32,15,RGB(11,15,9));
        box(108,114,24,9,RGB(17,22,13));
        person(48,108,RGB(13,16,24));
        person(88,108,RGB(13,16,24));
        person(151,108,RGB(18,13,8));
        person(182,108,RGB(18,13,8));
        player();
        return;
    }
    if(district==1){
        box(0,0,W,H,RGB(13,18,12));
        box(0,0,W,58,RGB(18,20,22));
        box(0,58,W,102,RGB(24,21,16));
        for(int y=62;y<160;y+=10) for(int x=(y%2?0:9);x<240;x+=18) box(x,y,8,1,RGB(29,25,19));
        building(8,8,65,48,RGB(21,17,14),RGB(8,13,23));
        building(87,5,67,51,RGB(24,18,12),RGB(25,13,5));
        building(167,8,65,48,RGB(19,17,16),RGB(10,10,13));
        box(13,76,42,22,RGB(16,11,7)); box(10,71,48,8,RGB(27,17,7));
        box(184,76,42,22,RGB(16,11,7)); box(181,71,48,8,RGB(27,17,7));
        box(18,80,32,3,RGB(29,23,12)); box(189,80,32,3,RGB(29,23,12));
        tree(3,38); tree(222,38);
        box(72,69,4,27,RGB(17,10,5)); box(68,65,12,5,RGB(27,22,13));
        box(158,69,4,27,RGB(17,10,5)); box(154,65,12,5,RGB(27,22,13));
        box(104,72,31,24,RGB(17,10,6)); box(100,68,39,7,RGB(29,18,7));
        box(109,75,21,3,RGB(31,24,10));
        person(63,104,RGB(8,14,23)); person(172,104,RGB(24,10,7));
        person(113,104,RGB(21,17,8));
        player();
        return;
    }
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
    box(117,72,5,18,RGB(18,10,5)); box(108,68,23,12,RGB(24,17,9));
    box(111,71,17,2,RGB(31,24,5));
    person(63,88,RGB(10,14,25)); person(172,91,RGB(24,10,7));
    player();
}
static void conversation_scene(void){
    box(0,0,W,H,RGB(5,8,14));
    box(0,0,W,25,RGB(12,17,27));
    glyphline(10,9,speaker==NPC_VENDOR?"MARKET VENDOR":speaker==NPC_TOWNSMAN?"CITY RESIDENT":speaker==NPC_CLERK?"LEDGER CLERK":speaker==NPC_JILL?"JILLS HOME":speaker==NPC_BED?"FAMILY BEDROOM":speaker==NPC_BECKETT?"BECKETT":speaker==NPC_COLEMAN?"COLEMAN":speaker==NPC_CAMPBELL?"CAMPBELL":speaker==NPC_NOAH?"NOAH":speaker==NPC_BLACKSMITH?"BLACKSMITH":"MARKET SQUARE");
    portrait(speaker);
    panel(88,34,140,74);
    if(speaker==NPC_VENDOR){
        if(page==0){glyphline(96,46,"GOOD DAY, TRAVELER.");glyphline(96,60,"POTIONS ARE 8 GOLD.");glyphline(96,82,"A: BUY  B: LEAVE");}
        else if(page==1){glyphline(96,48,last_purchase==2?"THE LEDGER? TAKE IT.":last_purchase?"HERE IS YOUR POTION.":"YOU NEED MORE GOLD.");glyphline(96,66,"TAKE CARE OUT THERE.");glyphline(96,88,"PRESS A TO CLOSE.");}
    }else if(speaker==NPC_TOWNSMAN){
        if(tough_defeated){
            if(page==0){glyphline(96,46,"I HAVE HAD ENOUGH.");glyphline(96,60,"LEAVE ME IN PEACE.");glyphline(96,82,"PRESS A TO CLOSE.");}
            else{glyphline(96,48,"THE STREET IS QUIETER.");glyphline(96,66,"YOU MAY MOVE ON.");glyphline(96,88,"PRESS A TO CLOSE.");}
        }else if(page==0){glyphline(96,46,"BUSY DAY, ISNT IT?");glyphline(96,60,"THIS CITY NEVER SLEEPS.");glyphline(96,82,"PRESS A TO CONTINUE.");}
        else{glyphline(96,48,"HAND OVER YOUR GOLD.");glyphline(96,66,"I WILL TAKE IT BY FORCE.");glyphline(96,88,"PRESS A TO FIGHT.");}
    }else if(speaker==NPC_CLERK){
        if(ledger_quest==0){glyphline(96,46,"I LOST THE MERCHANT LEDGER.");glyphline(96,60,"ASK THE STALLKEEPER.");glyphline(96,82,"A: OFFER TO HELP.");}
        else if(ledger_quest==1){glyphline(96,46,"DID YOU FIND THE LEDGER?");glyphline(96,60,"THE STALLKEEPER HAD IT.");glyphline(96,82,"A: CLOSE.");}
        else if(ledger_quest==2){glyphline(96,46,"YOU FOUND MY LEDGER!");glyphline(96,60,"PLEASE TAKE 10 GOLD.");glyphline(96,82,"A: CLAIM REWARD.");}
        else{glyphline(96,46,"THANK YOU FOR YOUR HELP.");glyphline(96,60,"MY BOOKS ARE IN ORDER.");glyphline(96,82,"A: CLOSE.");}
    }else if(speaker==NPC_JILL){
        if(page==0){glyphline(96,46,"THE CHILDREN ASK FOR YOU.");glyphline(96,60,"THEY MISS YOUR COMPANY.");glyphline(96,82,"PRESS A TO CONTINUE.");}
        else{glyphline(96,48,"WILL YOU BE HOME TONIGHT?");glyphline(96,66,"WE WILL KEEP THE LAMP LIT.");glyphline(96,88,"PRESS A TO CLOSE.");}
    }else if(speaker==NPC_BED){
        glyphline(96,48,"YOU REST IN YOUR OWN HOME.");
        glyphline(96,64,"YOUR STRENGTH IS RESTORED.");
        glyphline(96,88,"PRESS A TO CONTINUE.");
    }else if(speaker==NPC_BECKETT){
        glyphline(96,48,"DAD, WILL YOU PLAY WITH ME?");
        glyphline(96,64,"I SAVED A STORY FOR YOU.");
        glyphline(96,88,"PRESS A TO CLOSE.");
    }else if(speaker==NPC_COLEMAN){
        glyphline(96,48,"I HELPED WITH THE HOUSE.");
        glyphline(96,64,"DID YOU SEE WHAT I MADE?");
        glyphline(96,88,"PRESS A TO CLOSE.");
    }else if(speaker==NPC_CAMPBELL){
        glyphline(96,48,"I LIKE WHEN WE ARE HOME.");
        glyphline(96,64,"WILL YOU STAY A WHILE?");
        glyphline(96,88,"PRESS A TO CLOSE.");
    }else if(speaker==NPC_NOAH){
        glyphline(96,48,"THE LITTLE ONE REACHES UP.");
        glyphline(96,64,"A FAMILIAR, HAPPY SMILE.");
        glyphline(96,88,"PRESS A TO CLOSE.");
    }else if(speaker==NPC_RESIDENT){
        if(page==0){glyphline(96,46,"GOOD DAY, NEIGHBOR.");glyphline(96,60,"THINGS HAVE BEEN QUIET HERE.");glyphline(96,82,"PRESS A TO CONTINUE.");}
        else{glyphline(96,48,"THE CITY HAS CHANGED LATELY.");glyphline(96,66,"PEOPLE KEEP TO THEMSELVES.");glyphline(96,88,"PRESS A TO CLOSE.");}
    }else if(speaker==NPC_BLACKSMITH){
        if(page==0){glyphline(96,46,"A TEMPERED BLADE.");glyphline(96,60,"20 GOLD. STRONGER STRIKES.");glyphline(96,82,"A: BUY  B: LEAVE.");}
        else{glyphline(96,48,last_purchase==3?"YOUR BLADE IS READY.":last_purchase==4?"NOT ENOUGH GOLD.":"YOUR BLADE IS ALREADY TEMPERED.");glyphline(96,66,"YOUR STRIKES WILL HIT HARDER.");glyphline(96,88,"PRESS A TO CLOSE.");}
    }else{
        if(page==0){glyphline(96,48,"MARKET SQUARE");glyphline(96,64,"THE HEART OF THE CITY.");glyphline(96,88,"PRESS A TO READ.");}
        else{glyphline(96,48,"MERCHANTS GATHER HERE.");glyphline(96,64,"WATCH YOUR PURSE.");glyphline(96,88,"PRESS A TO CLOSE.");}
    }
    panel(4,116,232,40);
    glyphline(12,125,"A: NEXT");
    if(speaker==NPC_VENDOR&&page==0) glyphline(12,140,"B: LEAVE");
    else glyphline(12,140,"B: CLOSE");
    char status[24]="GOLD ";
    int n=gold, pos=5;
    if(n>=100) status[pos++]=(char)('0'+(n/100)%10);
    if(n>=10) status[pos++]=(char)('0'+(n/10)%10);
    status[pos++]=(char)('0'+n%10); status[pos]=0;
    glyphline(174,125,status);
    char bag[20]="POTIONS ";
    n=potions; pos=8;
    if(n>=10) bag[pos++]=(char)('0'+(n/10)%10);
    bag[pos++]=(char)('0'+n%10); bag[pos]=0;
    glyphline(174,140,bag);
}
static void journal_scene(void){
    box(0,0,W,H,RGB(7,10,15));
    box(0,0,W,27,RGB(15,20,29));
    glyphline(12,10,"QUEST JOURNAL");
    panel(8,35,224,91);
    glyphline(18,45,"CITY OF DESTRUCTION");
    glyphline(18,61,"LOST MERCHANT LEDGER");
    if(ledger_quest==0){
        glyphline(18,75,"NOT ACCEPTED - FIND THE CLERK.");
    }else if(ledger_quest==1){
        glyphline(18,75,"ASK THE STALLKEEPER.");
    }else if(ledger_quest==2){
        glyphline(18,75,"RETURN TO THE LEDGER CLERK.");
    }else{
        glyphline(18,75,"COMPLETE - REWARD: 10 GOLD.");
    }
    glyphline(18,94,"STREET CHALLENGE");
    if(street_quest==0) glyphline(18,109,"NOT FACED.");
    else if(street_quest==1) glyphline(18,109,"IN PROGRESS.");
    else glyphline(18,109,"COMPLETE - REWARD: 5 GOLD.");
    panel(8,132,224,24);
    glyphline(17,141,"SELECT OR B: CLOSE");
}
static void pause_scene(void){
    box(0,0,W,H,RGB(5,8,14)); box(0,0,W,25,RGB(15,20,29));
    glyphline(12,9,menu_page==0?"ADVENTURER MENU":menu_page==1?"WORLD MAP":menu_page==2?"INVENTORY":"EQUIPMENT");
    if(menu_page==0){
        panel(18,32,204,104);
        const char *items[5]={"RESUME","MAP","INVENTORY","QUEST JOURNAL","EQUIPMENT"};
        for(int i=0;i<5;i++){if(i==menu_choice)box(29,43+i*17,182,14,RGB(20,17,5));glyphline(40,47+i*17,items[i]);}
        panel(18,141,204,15);glyphline(25,146,"UP DOWN SELECT  A: OPEN  B: CLOSE");
    }else if(menu_page==1){
        panel(8,31,224,111);glyphline(18,40,"CITY OF DESTRUCTION");
        box(14,83,64,22,RGB(18,17,14));box(87,53,66,22,RGB(14,20,17));
        box(158,83,68,22,RGB(18,17,14));box(87,113,66,20,RGB(19,14,12));
        if(district==0)box(14,83,64,22,RGB(24,21,6));
        if(district==1||district==4)box(87,53,66,22,RGB(24,21,6));
        if(district==2)box(158,83,68,22,RGB(24,21,6));
        if(district==3)box(87,113,66,20,RGB(24,21,6));
        glyphline(21,92,"MARKET");glyphline(95,61,"MERCHANT");glyphline(165,92,"RESIDENTIAL");glyphline(97,120,"HOME CRAFT");
        panel(8,145,224,12);glyphline(16,149,"B: BACK");
    }else if(menu_page==2){
        panel(12,35,216,100);glyphline(23,46,"CARRIED ITEMS");
        glyphline(23,65,"HEALING POTIONS");glyphline(23,88,"GOLD");
        char nbuf[8];int n=gold,p=0;if(n>=100)nbuf[p++]='0'+n/100;if(n>=10)nbuf[p++]='0'+(n/10)%10;nbuf[p++]='0'+n%10;nbuf[p]=0;glyphline(185,88,nbuf);
        char qbuf[4];qbuf[0]='0'+(potions/10)%10;qbuf[1]='0'+potions%10;qbuf[2]=0;glyphline(185,65,qbuf);
        panel(12,142,216,14);glyphline(20,147,"B: BACK");
    }else{
        panel(12,35,216,100);glyphline(23,46,"EQUIPPED WEAPON");
        glyphline(23,68,weapon_level?"TEMPERED BLADE":"TRAVELERS BLADE");
        glyphline(23,88,weapon_level?"DAMAGE: 10":"DAMAGE: 6");glyphline(23,108,"ARMOR: NONE");
        panel(12,142,216,14);glyphline(20,147,"B: BACK");
    }
}
static int near(int x,int y,int tx,int ty,int r){
    int dx=x-tx,dy=y-ty; return dx*dx+dy*dy<=r*r;
}
static int blocked(int x,int y){
    if(interior) return 0;
    if(district==4){
        if(x>7&&x<79&&y>6&&y<63 && !(x>34&&x<51&&y>47)) return 1; if(x>161&&x<233&&y>6&&y<63 && !(x>189&&x<207&&y>47)) return 1;
        if(x>76&&x<164&&y>13&&y<86) return 1; if(x>12&&x<67&&y>96&&y<132) return 1; if(x>173&&x<227&&y>96&&y<132) return 1; return 0;
    }
    if(district==3){
        if(x>12&&x<88&&y>55&&y<96) return 1;
        if(x>148&&x<223&&y>12&&y<53) return 1;
        if(x>150&&x<220&&y>63&&y<103) return 1;
        if(x>89&&x<151&&y>15&&y<42) return 1;
        return 0;
    }
    if(district==2){
        if(x>7&&x<79&&y>6&&y<63) return 1;
        if(x>161&&x<233&&y>6&&y<63) return 1;
        if(x>76&&x<164&&y>18&&y<101 && !(x>106&&x<134&&y>84)) return 1;
        if(near(x,y,11,85,10)||near(x,y,228,85,10)) return 1;
        return 0;
    }
    if(district==1){
        if(x>5&&x<77&&y>8&&y<62) return 1;
        if(x>84&&x<157&&y>5&&y<62) return 1;
        if(x>163&&x<235&&y>8&&y<62) return 1;
        if(x>5&&x<59&&y>71&&y<101) return 1;
        if(x>177&&x<231&&y>71&&y<101) return 1;
        if(near(x,y,11,48,10)||near(x,y,228,48,10)) return 1;
        return 0;
    }
    if(x>9&&x<77&&y>12&&y<62) return 1;
    if(x>85&&x<155&&y>7&&y<62) return 1;
    if(x>163&&x<232&&y>12&&y<62) return 1;
    if(x>5&&x<58&&y>70&&y<101) return 1;
    if(x>177&&x<230&&y>70&&y<101) return 1;
    if(near(x,y,10,43,10)||near(x,y,232,43,10)) return 1;
    if(near(x,y,11,128,10)||near(x,y,228,128,10)) return 1;
    return 0;
}
static int facing_target(int tx,int ty){
    int dx=tx-px,dy=ty-py;
    if(dx*dx+dy*dy>30*30) return 0;
    if(facing==0 && dy>0 && abs(dx)<19) return 1;
    if(facing==1 && dy<0 && abs(dx)<19) return 1;
    if(facing==2 && dx<0 && abs(dy)<19) return 1;
    if(facing==3 && dx>0 && abs(dy)<19) return 1;
    return 0;
}
static void interaction_hint(void){
    if(interior){panel(4,136,100,20);glyphline(11,143,"A: EXIT");return;}
    if(district==2&&(facing_target(55,111)||facing_target(95,111)||facing_target(158,111)||facing_target(189,111))){panel(4,136,82,20);glyphline(11,143,"A: TALK");
    }else if((district==0||district==1)&&(facing_target(42,60)||facing_target(120,60)||facing_target(197,60))||
             (district==2&&(facing_target(43,60)||facing_target(197,60)))){
        panel(4,136,100,20); glyphline(11,143,"A: ENTER");
    }else if(district==3&&facing_target(50,70)){
        panel(4,136,82,20); glyphline(11,143,"A: REST");
    }else if(district==3&&(facing_target(120,81)||facing_target(91,108)||facing_target(148,108)||facing_target(91,128)||facing_target(148,128))){
        panel(4,136,82,20); glyphline(11,143,"A: TALK");
    }else if((!district&&(facing_target(70,100)||facing_target(178,102)))||
       (district==1&&(facing_target(70,116)||facing_target(178,116)))){
        panel(4,136,82,20);
        glyphline(11,143,"A: TALK");
    }else if(district==4&&facing_target(120,96)){
        panel(4,136,100,20); glyphline(11,143,"A: TALK");
    }else if(district&&facing_target(120,118)){
        panel(4,136,82,20); glyphline(11,143,"A: TALK");
    }else if((!district&&facing_target(120,80))||(district&&facing_target(120,90))){
        panel(4,136,82,20);
        glyphline(11,143,"A: READ");
    }
}
static void world_status(void){
    panel(124,4,112,17);
    glyphline(130,10,district==4?"CRAFTSMENS ROW":district==3?"JILLS HOME":district==2?"RESIDENTIAL":district==1?"MERCHANT ROW":"MARKET SQUARE");
    char status[28]="HP ";
    int n=player_hp, pos=3;
    if(n>=10) status[pos++]=(char)('0'+(n/10)%10);
    status[pos++]=(char)('0'+n%10);
    status[pos++]=' '; status[pos++]='G'; status[pos++]=' ';
    n=gold;
    if(n>=100) status[pos++]=(char)('0'+(n/100)%10);
    if(n>=10) status[pos++]=(char)('0'+(n/10)%10);
    status[pos++]=(char)('0'+n%10);
    status[pos++]=' '; status[pos++]='P'; status[pos++]=' ';
    n=potions;
    if(n>=10) status[pos++]=(char)('0'+(n/10)%10);
    status[pos++]=(char)('0'+n%10);
    status[pos]=0;
    panel(4,4,112,17);
    glyphline(9,10,status);
}
static void start_talk(int who){ talk=1; speaker=who; page=0; last_purchase=0; }
static void battle_scene(void){
    box(0,0,W,H,RGB(10,15,22)); box(0,90,W,70,RGB(12,20,13));
    box(142,73,82,9,RGB(18,20,18));
    box(174,38,20,24,RGB(22,12,7)); box(177,30,14,15,RGB(27,18,11));
    box(176,28,16,6,RGB(12,7,4)); box(179,44,3,2,RGB(1,1,1)); box(187,44,3,2,RGB(1,1,1));
    box(171,61,26,17,RGB(18,8,7)); box(38,102,78,8,RGB(18,20,18));
    box(59,72,18,20,RGB(27,18,12)); box(57,68,22,8,RGB(15,8,4));
    box(54,91,28,20,RGB(15,12,8)); box(57,109,7,8,RGB(17,9,4)); box(72,109,7,8,RGB(17,9,4));
    panel(8,8,112,42); glyphline(16,16,"STREET TOUGH"); glyphline(16,29,"HP");
    box(39,29,72,7,RGB(12,5,5)); if(enemy_hp>0) box(39,29,enemy_hp*4,7,RGB(8,25,10));
    panel(128,8,104,42); glyphline(136,16,"CHRISTIAN"); glyphline(136,29,"HP");
    box(159,29,65,7,RGB(12,5,5)); if(player_hp>0) box(159,29,player_hp*65/24,7,RGB(8,25,10));
    if(battle_msg==0){
        panel(4,96,232,60);
        glyphline(12,102,"WHAT WILL YOU DO?");
        box(10+choice*73,112,67,15,RGB(20,17,5));
        box(10+choice*73,112,3,15,RGB(31,25,7));
        glyphline(18,116,choice==0?"> FIGHT":"  FIGHT");
        glyphline(91,116,choice==1?"> ITEM":"  ITEM");
        glyphline(164,116,choice==2?"> RUN":"  RUN");
        glyphline(12,140,"UP DOWN TO SELECT - A TO CONFIRM");
    }else{
        panel(4,120,232,36);
        if(battle_msg==1){glyphline(12,128,"YOU STRIKE THE STREET TOUGH!");glyphline(12,142,"PRESS A TO CONTINUE.");}
        else if(battle_msg==2){glyphline(12,128,"THE TOUGH HITS BACK!");glyphline(12,142,"PRESS A TO CONTINUE.");}
        else if(battle_msg==3){glyphline(12,128,"YOU WIN THE ENCOUNTER!");glyphline(12,142,"PRESS A TO CONTINUE.");}
        else if(battle_msg==4){glyphline(12,128,"YOU ESCAPE THE FIGHT.");glyphline(12,142,"PRESS A TO CONTINUE.");}
        else if(battle_msg==5){glyphline(12,128,"YOU ARE WORN OUT.");glyphline(12,142,"PRESS A TO RETURN.");}
        else if(battle_msg==6){glyphline(12,128,"YOU USE A POTION.");glyphline(12,142,"PRESS A TO CONTINUE.");}
        else if(battle_msg==7){glyphline(12,128,"YOU HAVE NO POTIONS.");glyphline(12,142,"PRESS A TO RETURN.");}
        else if(battle_msg==8){glyphline(12,128,"YOU ARE ALREADY AT FULL HEALTH.");glyphline(12,142,"PRESS A TO RETURN.");}
    }
}
static void start_battle(void){battle=1;choice=0;enemy_hp=18;battle_msg=0;}
static void battle_input(u16 down){
    if(battle_msg){
        if(down&KEY_A){
            if(battle_msg==3){gold+=5;player_hp=24;tough_defeated=1;street_quest=2;battle=0;talk=0;}
            else if(battle_msg==4){battle=0;talk=0;}
            else if(battle_msg==5){player_hp=12;battle=0;talk=0;}
            else if(battle_msg==1||battle_msg==6){
                player_hp-=4;
                if(player_hp<=0) battle_msg=5;
                else battle_msg=2;
            }else if(battle_msg==2||battle_msg==7||battle_msg==8) battle_msg=0;
        }
        return;
    }
    if(down&(KEY_LEFT|KEY_UP)){choice=(choice+2)%3;return;}
    if(down&(KEY_RIGHT|KEY_DOWN)){choice=(choice+1)%3;return;}
    if(down&KEY_B){battle_msg=4;return;}
    if(down&KEY_A){
        if(choice==0){
            enemy_hp-=(weapon_level?10:6);
            if(enemy_hp<=0){battle_msg=3;return;}
            battle_msg=1;
        }else if(choice==1){
            if(potions>0&&player_hp<24){
                potions--;player_hp+=10;if(player_hp>24)player_hp=24;
                battle_msg=6;
            }else battle_msg=(potions<=0)?7:8;
        }else battle_msg=4;
    }
}
int main(void){
    irqInit(); irqEnable(IRQ_VBLANK); SetMode(MODE_3|BG2_ENABLE); load_game();
    while(1){
        scanKeys();
        u16 down=keysDown(), held=keysHeld();
        if(!talk&&!battle&&!journal&&!pause_menu&&(down&KEY_START)){pause_menu=1;menu_page=0;menu_choice=0;}
        if(!talk&&!battle&&!pause_menu&&(down&KEY_SELECT)) journal=1;
        if(pause_menu){
            if(menu_page==0){
                if(down&KEY_B) pause_menu=0;
                else if(down&KEY_UP) menu_choice=(menu_choice+4)%5;
                else if(down&KEY_DOWN) menu_choice=(menu_choice+1)%5;
                else if(down&KEY_A){
                    if(menu_choice==0)pause_menu=0;
                    else if(menu_choice==1)menu_page=1;
                    else if(menu_choice==2)menu_page=2;
                    else if(menu_choice==3){pause_menu=0;journal=1;}
                    else menu_page=3;
                }
            }else if(down&KEY_B)menu_page=0;
        }else if(journal){
            if(down&(KEY_B|KEY_SELECT)) journal=0;
        }else if(talk){
            if(down&KEY_B) talk=0;
            else if(down&KEY_A){
                if(speaker==NPC_TOWNSMAN&&page==1&&!tough_defeated){street_quest=1;talk=0;start_battle();}
                else if(speaker==NPC_CLERK){
                    if(ledger_quest==0) ledger_quest=1;
                    else if(ledger_quest==2){ledger_quest=3;gold+=10;}
                    talk=0;
                }else if(speaker==NPC_BLACKSMITH&&page==0){
                    if(weapon_level) last_purchase=0;
                    else if(gold>=20){gold-=20;weapon_level=1;last_purchase=3;save_game();}
                    else last_purchase=4;
                    page=1;
                }else if(speaker==NPC_VENDOR&&page==0){
                    if(district&&ledger_quest==1){ledger_quest=2;page=1;last_purchase=2;}
                    else{if(gold>=8){gold-=8;potions++;last_purchase=1;}
                    page=1;}
                }else if(page==0) page=1;
                else talk=0;
            }
        }else if(battle){
            battle_input(down);
        }else{
            int speed=(held&KEY_B)?11:8;
            int nx=px, ny=py, moving=0;
            if(held&KEY_UP){ny-=speed;facing=1;moving=1;}
            if(held&KEY_DOWN){ny+=speed;facing=0;moving=1;}
            if(held&KEY_LEFT){nx-=speed;facing=2;moving=1;}
            if(held&KEY_RIGHT){nx+=speed;facing=3;moving=1;}
            if(interior){if(nx<22)nx=22;if(nx>218)nx=218;if(ny<38)ny=38;if(ny>140)ny=140;px=nx;py=ny;}
            else{if(nx<7)nx=7;if(nx>233)nx=233;if(ny<65)ny=65;if(ny>145)ny=145;
            if(!blocked(nx,ny)){px=nx;py=ny;}}
            if(district==0&&px>=232){district=1;px=12;py=112;}
            else if(district==1&&px<=8){district=0;px=228;py=112;}
            else if(district==1&&px>=232){district=2;px=12;py=112;}
            else if(district==2&&px<=8){district=1;px=228;py=112;}
            else if((district==3||district==4)&&py>=145&&px>96&&px<144){district=2;px=120;py=105;}
            else if(district==2&&py>=145&&px>96&&px<144){district=4;px=120;py=135;}
            if(moving) anim++;
            if(down&KEY_A){
                if(interior&&facing_target(120,145)) leave_interior();
                else if(interior) { }
                else if(district==2&&facing_target(55,111)) start_talk(NPC_RESIDENT);
                else if(district==2&&facing_target(95,111)) start_talk(NPC_RESIDENT);
                else if(district==2&&facing_target(158,111)) start_talk(NPC_RESIDENT);
                else if(district==2&&facing_target(189,111)) start_talk(NPC_RESIDENT);
                else if((district==0||district==1)&&facing_target(42,60)) enter_interior(1);
                else if((district==0||district==1)&&facing_target(120,60)) enter_interior(2);
                else if((district==0||district==1)&&facing_target(197,60)) enter_interior(1);
                else if(district==2&&facing_target(43,60)) enter_interior(2);
                else if(district==2&&facing_target(197,60)) enter_interior(2);
                else if(!district&&facing_target(70,100)) start_talk(NPC_VENDOR);
                else if(!district&&facing_target(178,102)) start_talk(NPC_TOWNSMAN);
                else if(!district&&facing_target(120,80)) start_talk(NPC_SIGN);
                else if(district&&facing_target(70,116)) start_talk(NPC_VENDOR);
                else if(district&&facing_target(178,116)) start_talk(NPC_TOWNSMAN);
                else if(district&&facing_target(120,90)) start_talk(NPC_SIGN);
                else if(district==1&&facing_target(120,118)) start_talk(NPC_CLERK);
                else if(district==2&&facing_target(120,96)){district=3;px=120;py=130;}
                else if(district==2&&facing_target(120,105)) start_talk(NPC_JILL);
                else if(district==4&&facing_target(120,96)) start_talk(NPC_BLACKSMITH);
                else if(district==3&&facing_target(50,70)){player_hp=24;start_talk(NPC_BED);save_game();}
                else if(district==3&&facing_target(120,81)) start_talk(NPC_JILL);
                else if(district==3&&facing_target(91,108)) start_talk(NPC_BECKETT);
                else if(district==3&&facing_target(148,108)) start_talk(NPC_COLEMAN);
                else if(district==3&&facing_target(91,128)) start_talk(NPC_CAMPBELL);
                else if(district==3&&facing_target(148,128)) start_talk(NPC_NOAH);
            }
        }
        if(!interior && (down || (anim && (anim&7)==0))) save_game();
        if(pause_menu) pause_scene(); else if(journal) journal_scene(); else if(battle) battle_scene(); else if(talk) conversation_scene(); else { world_scene(); world_status(); interaction_hint(); }
        /* Present a complete frame only during VBlank to prevent flicker. */
        VBlankIntrWait();
        volatile u32 *dma_src=(volatile u32*)0x040000D4;
        volatile u32 *dma_dst=(volatile u32*)0x040000D8;
        volatile u32 *dma_cnt=(volatile u32*)0x040000DC;
        *dma_src=(u32)frame_buffer;
        *dma_dst=(u32)VRAM;
        *dma_cnt=(1u<<31)|(1u<<26)|(W*H/2);
        while(*dma_cnt & (1u<<31)){}
    }
}