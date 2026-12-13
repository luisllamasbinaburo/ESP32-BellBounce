// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include <memory>

namespace arcade {
class Game {
public:
    bool begin(int width,int height);
    void update(uint32_t dt,bool a=false,bool b=false,float x=0,float y=0);
    void composeRows(int y,int count,uint16_t* out,bool swap=false) const;
    int width() const { return w_; }
    int height() const { return h_; }
    size_t memoryBytes() const { return sizeof(*this)+240*135*2; }
    bool demo() const { return bot; }
    bool ended() const { return over; }
    bool paused() const { return pause; }
    int roundNumber() const { return attempts; }
    int points() const { return score; }
    int ticks() const { return tick; }
private:
    std::unique_ptr<uint16_t[]> pixels;
    int w_=0,h_=0,tick=0,score=0,wait=0;
    uint32_t carry=0,seed=1;
    bool bot=true,pause=false,over=false,won=false;
    bool A=false,B=false,tapA=false,tapB=false;
    float tx=0,ty=0;
    void restart(bool automatic);
    void finish(bool victory=false);
    int randomInt(int limit);
    void reset();
    void step();
    void draw();
    void render();
    void box(int x,int y,int w,int h,uint16_t c);
    void dot(int x,int y,uint16_t c);
    void line(int x,int y,int u,int v,uint16_t c);
    void disc(int x,int y,int radius,uint16_t c,bool fill=true);
    void text(int x,int y,const char* s,uint16_t c,int size=1);
    void number(int x,int y,int value,uint16_t c,int size=1);
    void stars(int scroll);
    struct Tower { int x,y,blocks,flash; bool chimed; };
    Tower towers[3]{};
    int attempts=0,level=0,angle=0,power=0,flight=0,bounces=0,delay=0;
    int aim=0,planned=0;
    float x=0,y=0,vx=0,vy=0;
    void stage();
    void ready();
    void choose();
    void launch();
    void bell(const Tower& tower);
};
}
