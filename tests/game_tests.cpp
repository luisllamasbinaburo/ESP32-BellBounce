// SPDX-License-Identifier: Apache-2.0
#include "Game.h"
#include <cstdio>
#include <vector>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Failure at %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main() {
    for (int w:{240,320}) {
        int h=w*135/240;
        arcade::Game game,reference;
        CHECK(!game.begin(-1,h));
        CHECK(game.begin(w,h) && reference.begin(w,h));
        CHECK(game.demo());
        std::vector<uint16_t> a(w*h),b(w*h),out(w*h+2,1234);
        for (int i=0;i<60;i++) game.update(50);
        for (int i=0;i<150;i++) reference.update(20);
        game.composeRows(0,h,a.data());
        reference.composeRows(0,h,b.data());
        CHECK(a==b);
        for (int y=0;y<h;y+=7)
            game.composeRows(y,h-y<7?h-y:7,out.data()+1+y*w,true);
        CHECK(out.front()==1234 && out.back()==1234);
        for (int i=0;i<w*h;i++) CHECK(out[i+1]==uint16_t((a[i]<<8)|(a[i]>>8)));
        game.update(20,true);
        CHECK(!game.demo() && game.ticks()==1);
        game.update(20);
        game.update(20,true,true);
        CHECK(game.paused());
        int t=game.ticks();
        game.update(180);
        CHECK(game.ticks()==t);
        game.update(20,true,true);
        CHECK(!game.paused() && game.ticks()>t);
        game.update(20);
        int round=game.roundNumber();
        for (int i=0;i<120;i++) {
            game.update(20,i<23,false,0,0);
        }
        CHECK(game.roundNumber()!=round);
        bool result=false;
        for (int i=0;i<1200;i++) {
            game.update(100,i%9<3,false,0,0);
            if (game.ended()) {
                result=true;
                game.update(20);
                game.update(20,true);
                CHECK(!game.ended() && !game.demo() && game.ticks()==1);
                break;
            }
        }
        CHECK(result);
        int best=0;
        for (int i=0;i<500;i++) {
            reference.update(100);
            if (reference.points()>best) best=reference.points();
        }
        std::printf("Demo best %d\n",best);
        CHECK(best>=900);
    }
}
