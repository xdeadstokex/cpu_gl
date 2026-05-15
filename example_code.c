#include <stdio.h>
#include <string.h>
#include <math.h>

#include "cpu_gl.h"

// func prototypes
int init();
int control();
void process();
void render();
void cleanup();

//###############################################
//####               MAIN ZONE               ####
//###############################################
// Entry point
int main(int argc, char** argv){
(void)argc; (void)argv; // suppress unused warnings

if(!init()){ return 0; }

// main loop
for(;;){
if(!control()){ break; }
process();
render();
}

cleanup();
return 1;
}


//###############################################
// IMPLEMENTATION
//###############################################
// global data
window_data window;
img_data canva;

//======================
// init func
//======================
int init(){
if(!init_gl()){ return 0; }

init_window(&window, 800, 600, "main");
init_img(&canva, 30, 50);

for(int a = 0; a < canva.w * canva.h; ++a){
canva.data[a] = (color_data){0, 0, 0, 0};
canva.data[a].r = 0xFF;
}
return 1;
}


//======================
// control func
//======================
int control(){
int resize_signal = 0;
int quit = 0;
int mouse_motion = 0;

// main event loop section
for(;;){
if(get_next_event(&window) <= 0){ break; }
if(window.quit){ quit = 1; break; }
if(window.resize_signal == 1){ resize_signal = 1; }
if(window.mouse_motion == 1){ mouse_motion = 1; }
}

// event working
if(resize_signal == 1){ refit_fb(&window); }
if(quit){ return 0; }
if(window.key_q){ return 0; }
return 1;
}

//======================
// process func
//======================
void process(){
static int a = 0;
a += 1;

if(a == 1000){
for(int a = 0; a < canva.w * canva.h; ++a){
canva.data[a].r = 0;
canva.data[a].g = 0xFF;
canva.data[a].b = 0;
}
}

if(a == 2000){
for(int a = 0; a < canva.w * canva.h; ++a){
canva.data[a].r = 0;
canva.data[a].g = 0;
canva.data[a].b = 0xFF;
}
}

if(a == 3000){
a = 0;
for(int a = 0; a < canva.w * canva.h; ++a){
canva.data[a].r = 0xFF;
canva.data[a].g = 0;
canva.data[a].b = 0;
}
}

return;
}

//======================
// render func
//======================
void render(){
clear_fb(&window.fb);
copy_to_fb(&canva, &window.fb, window.mouse_x, window.mouse_y);
present_window(&window);
return;
}

//======================
// cleanup func
//======================
void cleanup(){
free(canva.data);
clean_up_window(&window);
clean_up_gl();
return;
}