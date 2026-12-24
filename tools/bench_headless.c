#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "engine.h"
static double now(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec + t.tv_nsec*1e-9; }
int main(int argc,char**argv){
    int frames = argc>1 ? atoi(argv[1]) : 300;
    static Renderer r; Game g; InputState in;
    if(!renderer_init(&r,GAME_W,GAME_H)) return 1;
    game_init(&g); game_start(&g); g.scene=SCENE_PLAY;
    memset(&in,0,sizeof in);
    /* aquecimento */
    for(int i=0;i<20;i++){ in.move_x=(i%120<60)?0.6f:-0.6f; game_update(&g,&in,1.0f/60.0f); game_render(&r,&g); renderer_flush(&r); }
    double tot=0, worst=0;
    for(int i=0;i<frames;i++){
        in.move_x=(i%120<60)?0.6f:-0.6f; game_update(&g,&in,1.0f/60.0f);
        double t0=now(); game_render(&r,&g); renderer_flush(&r); double dt=now()-t0;
        tot+=dt; if(dt>worst) worst=dt;
    }
    printf("ss=%d  pw=%dx%d  medio %.2f ms  pior %.2f ms  (%.1f FPS)\n", r.ss, r.pw, r.ph, 1000*tot/frames, 1000*worst, frames/tot);
    return 0;
}
