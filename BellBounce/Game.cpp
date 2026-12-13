// SPDX-License-Identifier: Apache-2.0
// Bitmap alphabet adapted from Luis Llamas' ESP32-EnterpriseD.
#include "Game.h"
#include <algorithm>
#include <math.h>
#include <new>
#include <cstdio>
#include <cstring>

namespace arcade {
constexpr uint16_t rgb(int r,int g,int b) {
    return uint16_t((r>>3)<<11 | (g>>2)<<5 | (b>>3));
}
constexpr uint16_t white=0xffff,cyan=rgb(68,238,255),pink=rgb(255,66,136),
                   gold=rgb(255,201,60),green=rgb(91,250,151),night=rgb(6,9,24);
int Game::randomInt(int limit) {
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return int(seed%unsigned(limit));
}
bool Game::begin(int w,int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    pixels.reset(new(std::nothrow) uint16_t[240*135]);
    if (!pixels) return false;
    w_=w; h_=h; A=B=false; tx=ty=0;
    restart(true);
    render();
    return true;
}
void Game::restart(bool automatic) {
    bot=automatic; pause=over=won=tapA=tapB=false;
    carry=0; seed=589; score=tick=wait=0;
    reset();
}
void Game::finish(bool victory) {
    over=true; won=victory; wait=0;
}
void Game::update(uint32_t dt,bool a,bool b,float x,float y) {
    const bool chord=a && b && !(A && B);
    const bool downA=a && !A,downB=b && !B;
    A=a; B=b;
    tx=std::max(-1.f,std::min(1.f,x));
    ty=std::max(-1.f,std::min(1.f,y));
    if (bot && (downA || downB)) restart(false);
    else if (over && (downA || downB)) restart(downB);
    else if (chord && !over) {
        pause=!pause;
        tapA=tapB=false;
    } else if (!pause) {
        tapA|=downA; tapB|=downB;
    }
    if (!pause) {
        carry+=std::min(dt,uint32_t(200));
        while (carry>=20) {
            carry-=20;
            if (over) {
                if (bot && ++wait>=45) restart(true);
            } else {
                ++tick;
                step();
            }
            tapA=tapB=false;
        }
    }
    render();
}
void Game::dot(int x,int y,uint16_t c) {
    if (unsigned(x)<240 && unsigned(y)<135) pixels[y*240+x]=c;
}
void Game::box(int x,int y,int w,int h,uint16_t c) {
    int l=std::max(x,0),r=std::min(240,x+w);
    if (r<=l) return;
    for (int j=std::max(y,0);j<std::min(y+h,135);j++)
        std::fill(pixels.get()+j*240+l,pixels.get()+j*240+r,c);
}
void Game::line(int x,int y,int u,int v,uint16_t c) {
    int n=std::max(1,std::max(abs(u-x),abs(v-y)));
    for (int i=0;i<=n;i++) dot(x+(u-x)*i/n,y+(v-y)*i/n,c);
}
void Game::disc(int x,int y,int r,uint16_t c,bool fill) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++) {
        int d=i*i+j*j;
        if (d<=r*r && (fill || d>=(r-1)*(r-1))) dot(x+i,y+j,c);
    }
}
void Game::text(int x,int y,const char* s,uint16_t c,int size) {
    static const char keys[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-";
    static const uint16_t glyphs[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        027575,065656,074447,065556,074647,074644,074557,055755,072227,011157,
        055655,044447,057755,057775,075557,075744,075573,075765,074717,072222,
        055557,055552,055775,055255,055222,071247,000700
    };
    for (;*s;s++,x+=4*size) {
        const char* p=strchr(keys,*s);
        if (!p) continue;
        for (int j=0;j<5;j++) for (int i=0;i<3;i++)
            if (glyphs[p-keys] & (1<<(14-3*j-i))) box(x+i*size,y+j*size,size,size,c);
    }
}
void Game::number(int x,int y,int v,uint16_t c,int size) {
    char buf[16];
    std::snprintf(buf,sizeof(buf),"%d",v);
    text(x,y,buf,c,size);
}
void Game::stars(int scroll) {
    for (int i=1;i<=95;i++) {
        int x=(i*173+i*i*41+scroll*(1+i%3))%240;
        dot(x,13+(i*61+i*i*9)%121,i%4?rgb(39,46,87):rgb(119,139,189));
    }
}
void Game::render() {
    box(0,0,240,135,night);
    draw();
    box(0,0,240,11,rgb(9,14,31));
    box(0,10,240,1,rgb(46,62,90));
    text(5,2,"BELL BOUNCE",gold);
    text(98,2,bot?"DEMO  A PLAY":"PLAYER",bot?gold:white);
    text(180,2,"SCORE",white);
    number(206,2,score,gold);
    if (pause || over) {
        box(56,51,128,42,gold);
        box(57,52,126,40,night);
        const char* title=pause?"PAUSED":won?"YOU WIN":"GAME OVER";
        text(121-int(strlen(title))*4,60,title,white,2);
        const char* hint=pause?"A AND B TO RESUME":bot?"A TO PLAY":"A RETRY   B DEMO";
        text(120-int(strlen(hint))*2,78,hint,gold);
    }
}
void Game::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels.get()+(j*135/h_)*240;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*240/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}

static constexpr float gravity=.108f;
static float speed(int power) { return 2.45f+power*.055f; }
static float radians(int angle) { return angle*.017453293f; }
void Game::reset() {
    level=attempts=0;
    stage();
}
void Game::stage() {
    static const int heights[3][3]={{2,4,3},{4,2,5},{3,5,4}};
    for (int i=0;i<3;i++) {
        int h=heights[level][i];
        towers[i]={105+52*i,105-h*11,h,0,false};
    }
    attempts=0;
    ready();
}
void Game::ready() {
    x=23; y=94; vx=vy=0;
    angle=40; power=flight=bounces=0;
    delay=0;
    if (bot) choose();
}
// The demo uses the same discrete trajectory as the player. Reject paths
// that touch a stack before reaching the next unlit bell.
void Game::choose() {
    aim=40; planned=35;
    for (auto target:towers) if (!target.chimed) {
        float best=1e6f;
        for (int a=30;a<=60;a+=10) for (int p=1;p<=55;p++) {
            float u=speed(p)*cosf(radians(a)),v=-speed(p)*sinf(radians(a));
            float px=23,py=94;
            for (int k=0;k<110;k++) {
                px+=u; v+=gravity; py+=v;
                if (py<17 || py>109 || px>target.x+8) break;
                float dx=px-target.x,dy=py-target.y;
                float cost=dx*dx+dy*dy+.01f*p;
                if (cost<best) { best=cost; aim=a; planned=p; }
                bool blocked=false;
                for (auto t:towers) if (t.blocks && fabsf(px-t.x)<14 && py>t.y+3) blocked=true;
                if (blocked) break;
            }
        }
        break;
    }
}
void Game::launch() {
    vx=speed(power)*cosf(radians(angle));
    vy=-speed(power)*sinf(radians(angle));
    ++attempts;
    flight=1;
}
void Game::step() {
    for (auto& t:towers) {
        if (t.flash) --t.flash;
        if (t.y<105-t.blocks*11) t.y=std::min(t.y+2,105-t.blocks*11);
    }
    if (delay) {
        if (--delay) return;
        if (towers[0].chimed && towers[1].chimed && towers[2].chimed) {
            if (++level==3) { level=2; finish(true); }
            else stage();
        } else if (attempts>=6) finish();
        else ready();
        return;
    }
    if (!flight) {
        if (bot) {
            angle=aim;
            if (++power>=planned) launch();
        } else {
            if (tapB) angle=angle==60?20:angle+10;
            if (tick>1 && A && !B) power=std::min(55,power+1);
            else if (!A && (power || tapA)) launch();
        }
        return;
    }
    ++flight;
    x+=vx; vy+=gravity; y+=vy;
    if (y<16) { y=16; vy=fabsf(vy)*.8f; }
    if (y>109) { y=109; vy=-fabsf(vy)*.72f; vx*=.86f; ++bounces; }
    for (auto& t:towers) {
        float dx=x-t.x,dy=y-t.y;
        if (!t.chimed && dx*dx+dy*dy<=121) {
            t.chimed=true; t.flash=28; score+=100;
            t.blocks=0; vy=-2.35f; vx*=.8f;
        } else if (t.blocks && fabsf(dx)<14 && dy>3 && !t.flash) {
            --t.blocks; t.flash=7;
            score+=5; vy=-1.85f; vx*=.9f;
        }
    }
    if (x>245 || flight>155 || bounces>=3 ||
        (towers[0].chimed && towers[1].chimed && towers[2].chimed)) {
        delay=25; flight=0;
    }
}
void Game::bell(const Tower& t) {
    for (int i=0;i<t.blocks;i++) {
        int j=104-11*i;
        box(t.x-10,j,21,11,rgb(77,34,52));
        box(t.x-9,j+1,19,8,rgb(182,84,48));
        line(t.x-9,j+1,t.x+9,j+1,gold);
        line(t.x-8,j+7,t.x+7,j+2,rgb(235,143,69));
        dot(t.x+7,j+6,night); dot(t.x-7,j+3,night);
    }
    int u=t.x,v=t.y;
    uint16_t c=t.chimed?green:gold;
    if (t.flash>7) disc(u,v,8+(28-t.flash)/2,white,false);
    disc(u,v-6,2,night); disc(u,v+6,2,c);
    disc(u,v-1,6,night); disc(u,v-1,5,c);
    box(u-6,v,13,5,night); box(u-5,v,11,4,c);
    box(u-7,v+3,15,2,c); box(u-3,v-3,2,5,white);
    if (t.chimed) { line(u,v-10,u+3,v-13,white); dot(u-4,v-12,white); }
}
void Game::draw() {
    for (int j=11;j<115;j++) box(0,j,240,1,rgb(103+j,61+j,151-j/3));
    disc(172,46,22,rgb(255,187,94)); disc(172,46,18,rgb(255,227,144));
    for (int i=0;i<5;i++) {
        int u=(tick/7+61*i)%280-20,j=23+13*(i%3);
        box(u,j,28,2,rgb(255,184,147)); box(u+9,j-2,12,2,rgb(255,184,147));
    }
    for (int i=0;i<240;i++) {
        int top=53+abs((i+12)%111-55)*2/3;
        box(i,top,1,115-top,rgb(103,69,123));
        if (top<62) box(i,top,1,63-top,rgb(239,162,165));
        top=81+abs(i%74-37)/2;
        box(i,top,1,115-top,rgb(52,47,94));
    }
    for (int i=0;i<240;i+=13) {
        int h=9+(i*29)%20;
        for (int j=0;j<h;j++) box(i-j/4,114-h+j,1+j/2,1,rgb(23,39,66));
    }
    box(0,114,240,3,rgb(245,148,73));
    for (auto t:towers) bell(t);
    // A spring platform and its predicted arc.
    box(10,109,26,5,night); box(11,100,24,3,gold);
    for (int i=0;i<3;i++) line(15,104+i*2,30,102+i*2,white);
    if (!flight && !delay) {
        float u=speed(power)*cosf(radians(angle)),v=-speed(power)*sinf(radians(angle));
        for (int i=3;i<80;i+=3) {
            int a=23+int(u*i),b=94+int(v*i+gravity*i*(i+1)/2);
            if (a>=237 || b>109 || b<15) break;
            disc(a,b,1,white);
        }
    }
    if (!delay) {
        disc(int(x),int(y),6,night); disc(int(x),int(y),5,cyan);
        disc(int(x)-1,int(y)-2,2,white);
    }
    text(5,123,"STAGE",gold); number(29,123,level+1,white);
    text(43,123,"BALLS",gold); number(67,123,6-attempts,white);
    text(82,123,"ANGLE",gold); number(106,123,angle,white);
    text(130,123,"POWER",cyan); box(156,122,77,7,rgb(45,53,81));
    box(156,122,power*77/55,7,cyan);
}
}
