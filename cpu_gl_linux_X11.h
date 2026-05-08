#ifndef cpu_gl_H
#define cpu_gl_H

// phase out later
#include <stdio.h>
#include <stdlib.h> // rand()
#include <string.h> // memset
#include <math.h>
#include <unistd.h>  // Include for usleep

#include <time.h>


#define USE_RGBA




//###############################################
// NOTE
//###############################################
// naming convention:
// "signal": input 0,1 : off,on
/*
minimize_window — XIconifyWindow, does taskbar icon correctly
fullscreen_window — via _NET_WM_STATE_FULLSCREEN atom, proper fullscreen
borderless_window — via _MOTIF_WM_HINTS, set decorations to 0
set_window_pos — move window on screen
focus_window — XRaiseWindow + XSetInputFocus
show_window / hide_window — map/unmap, separate from minimize
*/




//###############################################
// DATA TYPE
//###############################################
#ifndef STRUCT_FB_DATA
#define STRUCT_FB_DATA
typedef struct{
int w; int h;		// in pixel
int pixel_bits;		// in bit per pixel
int pixel_format;	// 0=RGBA 1=ARGB 2=BGRA
void* data;			// store raw mem data of pixel
} fb_data;
#endif


#ifndef STRUCT_COLOR_DATA
#define STRUCT_COLOR_DATA
typedef struct{
unsigned char r; unsigned char g; unsigned char b;
unsigned char a;
} color_data;
#endif

#ifndef STRUCT_IMG_DATA
#define STRUCT_IMG_DATA
typedef struct{
int w; int h;		// in pixel
void* data;			// store color_data map
} img_data;
#endif

typedef struct{
//======================
// window info section
//======================
int w; int h;
int min_w; int min_h; // default 0,0 -> non set
int max_w; int max_h; // default 0,0 -> non set
int size; // w * h

fb_data fb; // display fb, dont touch raw data if you dont know what you are doing

//int display_main; // what main display the window is in

//======================
// event section
//======================
int mode_resizable;
int full_screen_signal_last;
int full_screen_mode; // 0: none, 1:full
int resize_signal;
int quit;

//======================
// kb section
//======================
int key_signal;
int key_a; int key_b; int key_c;
int key_d; int key_e; int key_f;
int key_g; int key_h; int key_i;
int key_j; int key_k; int key_l;
int key_m; int key_n; int key_o;
int key_p; int key_q; int key_r;
int key_s; int key_t; int key_u;
int key_v; int key_w; int key_x;
int key_y; int key_z;

int key_0; int key_1; int key_2;
int key_3; int key_4; int key_5;
int key_6; int key_7; int key_8;
int key_9;

int key_arrow_up; int key_arrow_down;
int key_arrow_left; int key_arrow_right;

int key_space;
int key_enter;
int key_escape;
int key_tab;
int key_backspace;
int key_capslock;
int key_shift_l; int key_shift_r;
int key_ctrl_l; int key_ctrl_r;
int key_alt_left; int key_alt_right;

//======================
// mouse section
//======================
int mouse_motion;
int mouse_x;
int mouse_y;

int mouse_click;
int mouse_click_left;
int mouse_click_right;
int mouse_click_middle;

int mouse_scroll;
int mouse_scroll_v; // vertical: 0,1 down,up (for hor scroll suggest shift + scroll)


//======================
// internal data section
//======================
char name[1024]; // window name

void* data; // internal data
// the below is for very advance use case, most wont use this.
// the code wont maintance this, it is devs choice
void* data_1;
void* data_2;
void* data_3;
void* data_4;
} window_data;


//###############################################
// FUNC PROTOTYPE
//###############################################
int init_gl();
void clean_up_gl();

int init_window(window_data* window, int w, int h, const char* name);
void clean_up_window(window_data* window);
//======================
// WINDOW MANAGEMENT FUNC
//======================
void present_window(window_data* window);
//void present_window(window_data* window, fb_data* src);									// push window frame buffer to screen
void resize_fb(window_data* window, int w, int h); 										// resize internal fb to wanted w,h
void refit_fb(window_data* window); 														// refit to current window w,h
int resize_window(window_data* window, int w, int h);										// resize to wanted w,h
void cap_window_size(window_data* window, int min_w, int min_h, int max_w, int max_h);		// cap the window to min/max resize
int maximize_window(window_data* window);													// maximize the window

//int init_fb(fb_data* src, int w, int h, int pixel_bits);	// set img ready to use, malloc a mem space for it
int init_fb(fb_data* src, int w, int h, int pixel_bits, int pixel_format);
//======================
// EVENT FUNC
//======================
int get_next_event(window_data* window);
// return: 0 -> no event, 1 -> have event and get it,
//the window internal mem for io serve as a input buffer,
//not a storing place, so dev should have their own signal storing buffers.










//###############################################
// END API DECLARE
//###############################################




//###############################################
// FUNC IMPLE
//###############################################
#include<stdio.h>
#include<stdlib.h>

#include<X11/Xlib.h>
#include<X11/Xutil.h>
#include<X11/Xatom.h>
#include <sys/shm.h>
#include <X11/extensions/XShm.h>
//###############################################
// DATA HELPER
//###############################################
static Display* cpu_gl_display = NULL;

typedef struct{
Window X11_window;
Atom WM_DELETE_WINDOW;
XImage* X11_window_buffer;
GC GC_default;
XVisualInfo visinfo;
XShmSegmentInfo shm_info;
int* keycode_map[256];
} cpu_gl_internal_data;

//###############################################
// FUNC
//###############################################

//===============================================
// init the cpu gl lib
//===============================================
int init_gl(){
cpu_gl_display = XOpenDisplay(0);
if(cpu_gl_display <= 0){ printf("No display available\n"); return 0; }
return 1;
}


void clean_up_gl(){
XCloseDisplay(cpu_gl_display);
cpu_gl_display = NULL;
}

//===============================================
// init the gl window
// not set name yet
//===============================================
int init_window(window_data* window, int w, int h, const char* name){
memset(window, 0x00, sizeof(window_data));

Window root = DefaultRootWindow(cpu_gl_display);
int scr_default = DefaultScreen(cpu_gl_display);

int screenBitDepth = 24;
XVisualInfo visinfo = {};
if(!XMatchVisualInfo(cpu_gl_display, scr_default, screenBitDepth, TrueColor, &visinfo)){ printf("No matching visual info\n"); exit(1); }

XSetWindowAttributes windowAttr;
windowAttr.bit_gravity = StaticGravity;
windowAttr.background_pixel = 0;
windowAttr.colormap = XCreateColormap(cpu_gl_display, root, visinfo.visual, AllocNone);
windowAttr.event_mask = StructureNotifyMask | KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask;
unsigned long attributeMask = CWBitGravity | CWBackPixel | CWColormap | CWEventMask;

Window X11_window = XCreateWindow(cpu_gl_display, root, 0, 0, w, h, 0, visinfo.depth, InputOutput, visinfo.visual, attributeMask, &windowAttr);
if(!X11_window){ printf("Window wasn't created properly\n"); exit(1); }

XStoreName(cpu_gl_display, X11_window, name);
XMapWindow(cpu_gl_display, X11_window);
XFlush(cpu_gl_display);

//######################
// created internal
//######################
cpu_gl_internal_data* internal = malloc(sizeof(cpu_gl_internal_data));
memcpy(&internal->X11_window, &X11_window, sizeof(Window));

Atom* delete_signal = &internal->WM_DELETE_WINDOW;
*delete_signal = XInternAtom(cpu_gl_display, "WM_DELETE_WINDOW", False);
if(!XSetWMProtocols(cpu_gl_display, X11_window, delete_signal, 1)){ printf("Couldn't register WM_DELETE_WINDOW property\n"); }

//######################
// setup window fb (SHM)
//######################
int pixel_bits = 32;
XShmSegmentInfo* shm_info = &internal->shm_info;

XImage* X11_window_buffer = XShmCreateImage(cpu_gl_display, visinfo.visual, visinfo.depth, ZPixmap, NULL, shm_info, w, h);
shm_info->shmid = shmget(IPC_PRIVATE, X11_window_buffer->bytes_per_line * X11_window_buffer->height, IPC_CREAT | 0777);
shm_info->shmaddr = X11_window_buffer->data = shmat(shm_info->shmid, 0, 0);
shm_info->readOnly = False;
XShmAttach(cpu_gl_display, shm_info);

window->fb.data = shm_info->shmaddr;
window->fb.w = w;
window->fb.h = h;
window->fb.pixel_bits = pixel_bits;
window->fb.pixel_format = 1;

GC GC_default = DefaultGC(cpu_gl_display, scr_default);
internal->X11_window_buffer = X11_window_buffer;
internal->GC_default = GC_default;
internal->visinfo = visinfo;

//######################
// mapping kb key
//######################
memset(internal->keycode_map, 0, sizeof(internal->keycode_map));
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_Left)]  = &window->key_arrow_left;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_Right)] = &window->key_arrow_right;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_Up)]= &window->key_arrow_up;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_Down)]  = &window->key_arrow_down;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_a)] = &window->key_a;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_b)] = &window->key_b;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_c)] = &window->key_c;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_d)] = &window->key_d;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_e)] = &window->key_e;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_f)] = &window->key_f;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_g)] = &window->key_g;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_h)] = &window->key_h;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_i)] = &window->key_i;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_j)] = &window->key_j;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_k)] = &window->key_k;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_l)] = &window->key_l;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_m)] = &window->key_m;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_n)] = &window->key_n;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_o)] = &window->key_o;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_p)] = &window->key_p;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_q)] = &window->key_q;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_r)] = &window->key_r;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_s)] = &window->key_s;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_t)] = &window->key_t;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_u)] = &window->key_u;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_v)] = &window->key_v;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_w)] = &window->key_w;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_x)] = &window->key_x;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_y)] = &window->key_y;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_z)] = &window->key_z;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_Shift_L)]   = &window->key_shift_l;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_Shift_R)]   = &window->key_shift_r;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_Control_L)] = &window->key_ctrl_l;
internal->keycode_map[XKeysymToKeycode(cpu_gl_display, XK_Control_R)] = &window->key_ctrl_r;

//######################
// record window metadata
//######################
window->data = internal;
window->w = w;
window->h = h;
window->size = w * h;

return 1;
}


//===============================================
// cleanup gl window
//===============================================
void clean_up_window(window_data* window){
XSync(cpu_gl_display, False); // flush all pending requests first
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
XShmDetach(cpu_gl_display, &internal->shm_info);
shmdt(internal->shm_info.shmaddr);
shmctl(internal->shm_info.shmid, IPC_RMID, 0);
XDestroyImage(internal->X11_window_buffer);
XDestroyWindow(cpu_gl_display, internal->X11_window);
free(internal);
window->data = NULL;
}
//===============================================
// init the gl window
// not set name yet
//===============================================
/*
void present_window(window_data* window, fb_data* src){
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
Window X11_window = internal->X11_window;
XImage* X11_window_buffer = internal->X11_window_buffer;
GC GC_default = internal->GC_default;
int w = window->w;
int h = window->h;

#ifdef USE_RGBA
unsigned int* buffer = (unsigned int*) window->fb.data;
unsigned int* buffer1 = (unsigned int*) src->data;
int total_pixel = src->w * src->h;
for(int idx = 0; idx < total_pixel; ++idx){
unsigned int pixel = buffer1[idx];
unsigned int r = pixel >> 24;
unsigned int g = pixel >> 16;
unsigned int b = pixel >> 8;
unsigned int a = pixel;
buffer[idx] = a << 24 | r << 16 | g << 8 | b;
}
#endif

XShmPutImage(cpu_gl_display, X11_window, GC_default, X11_window_buffer, 0, 0, 0, 0, w, h, False);
XFlush(cpu_gl_display);
return;
}
*/

void present_window(window_data* window){
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
Window X11_window = internal->X11_window;
XImage* X11_window_buffer = internal->X11_window_buffer;
GC GC_default = internal->GC_default;

XShmPutImage(cpu_gl_display, X11_window, GC_default, X11_window_buffer, 0, 0, 0, 0, window->fb.w, window->fb.h, False);
XSync(cpu_gl_display, False); // wait for X11 to response, avoiding calling for multiple draw when old draw not finished
XFlush(cpu_gl_display);
return;
}

//===============================================
// resize the window internal framebuffer
// into desired size
//===============================================
void resize_fb(window_data* window, int w, int h){
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
XShmSegmentInfo* shm_info = &internal->shm_info;

XShmDetach(cpu_gl_display, shm_info);
shmdt(shm_info->shmaddr);
shmctl(shm_info->shmid, IPC_RMID, 0);
XDestroyImage(internal->X11_window_buffer);

XImage* X11_window_buffer = XShmCreateImage(cpu_gl_display, internal->visinfo.visual, internal->visinfo.depth, ZPixmap, NULL, shm_info, w, h);
shm_info->shmid = shmget(IPC_PRIVATE, X11_window_buffer->bytes_per_line * X11_window_buffer->height, IPC_CREAT | 0777);
shm_info->shmaddr = X11_window_buffer->data = shmat(shm_info->shmid, 0, 0);
shm_info->readOnly = False;
XShmAttach(cpu_gl_display, shm_info);
XSync(cpu_gl_display, False); // wait for X11 to response
XFlush(cpu_gl_display); // flush so X11 confirms attach before next use

window->fb.data = shm_info->shmaddr;
window->fb.w = w;
window->fb.h = h;
internal->X11_window_buffer = X11_window_buffer;

window->w = w;
window->h = h;
window->size = w * h;
window->resize_signal = 0;
return;
}

//===============================================
// refit the window framebuffer
// into window current w h
//===============================================
void refit_fb(window_data* window){
resize_fb(window, window->w, window->h);
return;
}



//===============================================
// resize the window
//===============================================
int resize_window(window_data* window, int w, int h){
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
int result = XResizeWindow(cpu_gl_display, internal->X11_window, w, h);
if (result == BadValue){ 	printf("bad window resize value: %d !\n", result); return 0; }
if (result == BadWindow){ 	printf("cant resize window: %d !\n", result); return 0; }
return 1;
}

//===============================================
// resize the window
//===============================================
void cap_window_size(window_data* window, int min_w, int min_h, int max_w, int max_h){
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
XSizeHints hints = {};
if(min_w > 0 && min_h > 0){ hints.flags |= PMinSize; }
if(max_w > 0 && max_h > 0){ hints.flags |= PMaxSize; }

hints.min_width = min_w;
hints.min_height = min_h;
hints.max_width = max_w;
hints.max_height = max_h;

window->min_w = min_w;
window->min_h = min_h;
window->max_w = max_w;
window->max_h = max_h;
XSetWMNormalHints(cpu_gl_display, internal->X11_window, &hints);

return;
}

//===============================================
// resize the window
//===============================================
int maximize_window(window_data* window){
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
XClientMessageEvent ev = {};
Atom wmState = XInternAtom(cpu_gl_display, "_NET_WM_STATE", False);
Atom maxH = XInternAtom(cpu_gl_display, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
Atom maxV = XInternAtom(cpu_gl_display, "_NET_WM_STATE_MAXIMIZED_VERT", False);

if(wmState == None){ return 0; }

ev.type = ClientMessage;
ev.format = 32;
ev.window = internal->X11_window;
ev.message_type = wmState;
ev.data.l[0] = 2; // _NET_WM_STATE_TOGGLE 2 according to spec; Not defined in my headers
ev.data.l[1] = maxH;
ev.data.l[2] = maxV;
ev.data.l[3] = 1;

XSendEvent(cpu_gl_display, DefaultRootWindow(cpu_gl_display), False, SubstructureNotifyMask, (XEvent *)&ev);
return 1;
}

int show_window(window_data* window, int show_signal){
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
XUnmapWindow(cpu_gl_display, internal->X11_window);
return 1;
}


//===============================================
// init the gl window
// not set name yet
//===============================================
int init_fb(fb_data* src, int w, int h, int pixel_bits, int pixel_format){
src->w = w; src->h = h;
src->pixel_bits = pixel_bits;
src->pixel_format = pixel_format;
src->data = malloc(w * h * pixel_bits / 8);
return (src->data == NULL);
}


int init_img(img_data* src, int w, int h){
src->w = w; src->h = h;
src->data = malloc(w * h * sizeof(color_data));
return (src->data == NULL);
}

/*
void copy_to_fb(img_data* src, fb_data* dst, int x, int y){
int src_w = src->w; int src_h = src->h;
int dst_w = dst->w; int dst_h = dst->h;
if(src_w <= 0 || src_h <= 0 || dst_w <= 0 || dst_h <= 0){ return; }
unsigned int* dst_pixel = (unsigned int*)dst->data; // destination buffer
color_data* src_pixel = (color_data*)src->data; // source buffer

if(dst->pixel_format == 1){

int src_ix = 0;
int src_iy = 0;
for(;;){
int dst_ix = x + src_ix;
int dst_iy = y + src_iy;

if(dst_ix < 0 || dst_ix >= dst_w){ goto next_column; }
if(dst_iy < 0 || dst_iy >= dst_h){ goto next_line; }
int src_i = src_ix + src_iy * src_w;
int dst_i = dst_ix + dst_iy * dst_w;
color_data color = src_pixel[src_i];
dst_pixel[dst_i] =
(unsigned int)color.a << 24 |
(unsigned int)color.r << 16 |
(unsigned int)color.g << 8 |
(unsigned int)color.b;
//dst_pixel[dst_i] = src_pixel[src_i];

next_column:
src_ix += 1;
if(src_ix >= src_w){
next_line:
src_ix = 0;
src_iy += 1;
if(src_iy >= src_h){ break; }
}
}
return;







//int total_pixel = dst->w * dst->h;

//for(int idx = 0; idx < total_pixel; ++idx){
//color_data color = src_pixel[idx];
//dst_pixel[idx] =
//(unsigned int)color.a << 24 |
//(unsigned int)color.r << 16 |
//(unsigned int)color.g << 8 |
//(unsigned int)color.b;
//}

}

return;
}
*/


void clear_fb(fb_data* dst){
unsigned int* dst_pixel = (unsigned int*)dst->data;
memset(dst_pixel, 0, dst->w * dst->h * sizeof(unsigned int));
return;
}



void process_line_copy(color_data* src, unsigned int* dst, int pixels){
int total_loops = pixels / 4;
int remaining_pixels = pixels % 4;

for(int idx = 0; idx < total_loops; idx += 1){
color_data color0 = *src;
color_data color1 = *(src + 1);
color_data color2 = *(src + 2);
color_data color3 = *(src + 3);
*(dst)     = (unsigned int)color0.a << 24 | (unsigned int)color0.r << 16 | (unsigned int)color0.g << 8 | (unsigned int)color0.b;
*(dst + 1) = (unsigned int)color1.a << 24 | (unsigned int)color1.r << 16 | (unsigned int)color1.g << 8 | (unsigned int)color1.b;
*(dst + 2) = (unsigned int)color2.a << 24 | (unsigned int)color2.r << 16 | (unsigned int)color2.g << 8 | (unsigned int)color2.b;
*(dst + 3) = (unsigned int)color3.a << 24 | (unsigned int)color3.r << 16 | (unsigned int)color3.g << 8 | (unsigned int)color3.b;

dst += 4;
src += 4;
}


for(int idx = 0; idx < remaining_pixels; idx += 1){
color_data color0 = *src;
*(dst) = (unsigned int)color0.a << 24 | (unsigned int)color0.r << 16 | (unsigned int)color0.g << 8 | (unsigned int)color0.b;

dst += 1;
src += 1;
}

return;
}

/*
void process_line_copy(color_data* src, unsigned int* dst, int pixels){
int total_pixels = pixels;

for(;;){
if(total_pixels < 4){ break; }

color_data color0 = *src;
color_data color1 = *(src + 1);
color_data color2 = *(src + 2);
color_data color3 = *(src + 3);
*(dst)     = (unsigned int)color0.a << 24 | (unsigned int)color0.r << 16 | (unsigned int)color0.g << 8 | (unsigned int)color0.b;
*(dst + 1) = (unsigned int)color1.a << 24 | (unsigned int)color1.r << 16 | (unsigned int)color1.g << 8 | (unsigned int)color1.b;
*(dst + 2) = (unsigned int)color2.a << 24 | (unsigned int)color2.r << 16 | (unsigned int)color2.g << 8 | (unsigned int)color2.b;
*(dst + 3) = (unsigned int)color3.a << 24 | (unsigned int)color3.r << 16 | (unsigned int)color3.g << 8 | (unsigned int)color3.b;


dst += 4;
src += 4;
total_pixels -= 4;
}


for(;total_pixels > 0;){
color_data color0 = *src;
*(dst) = (unsigned int)color0.a << 24 | (unsigned int)color0.r << 16 | (unsigned int)color0.g << 8 | (unsigned int)color0.b;

total_pixels -= 1;
dst += 1;
src += 1;
}

return;
}
*/
void copy_to_fb(img_data* src, fb_data* dst, int x, int y){
int src_w = src->w; int src_h = src->h;
int dst_w = dst->w; int dst_h = dst->h;
if(src_w <= 0 || src_h <= 0 || dst_w <= 0 || dst_h <= 0){ return; }

if(x >= dst_w || x + src_w <= 0){ return; }
if(y >= dst_h || y + src_h <= 0){ return; }

int dst_x_begin = x;
int dst_y_begin = y;
int dst_x_end = x + src_w - 1;
int dst_y_end = y + src_h - 1;

if(dst_x_begin < 0){ dst_x_begin = 0; }
if(dst_y_begin < 0){ dst_y_begin = 0; }
if(dst_x_end >= dst_w){ dst_x_end = dst_w - 1; }
if(dst_y_end >= dst_h){ dst_y_end = dst_h - 1; }

int src_x_begin = dst_x_begin - x; // offset forward if clipped some len
int src_y_begin = dst_y_begin - y; // same


color_data* src_pixel_line = (color_data*) src->data; // source buffer
unsigned int* dst_pixel_line = (unsigned int*) dst->data; // destination buffer
unsigned int* dst_pixel_last_line = dst_pixel_line + (dst_x_begin + dst_y_end * dst_w);

int pixels_per_line = (dst_x_end - dst_x_begin) + 1;
int total_loops = pixels_per_line / 4;
int remaining_pixels = pixels_per_line % 4;

src_pixel_line = src_pixel_line + (src_x_begin + src_y_begin * src_w); // first src line
dst_pixel_line = dst_pixel_line + (dst_x_begin + dst_y_begin * dst_w); // first dst line

//######################
// main process loop
//######################

for (;;){

//######################
// process pixel line
//######################
color_data* src_pixel = src_pixel_line;
unsigned int* dst_pixel = dst_pixel_line;
//process_line_copy(src_pixel, dst_pixel, pixels_per_line);
for(int idx = 0; idx < total_loops; idx += 1){
color_data color0 = *src_pixel;
color_data color1 = *(src_pixel + 1);
color_data color2 = *(src_pixel + 2);
color_data color3 = *(src_pixel + 3);
*(dst_pixel)     = (unsigned int)color0.a << 24 | (unsigned int)color0.r << 16 | (unsigned int)color0.g << 8 | (unsigned int)color0.b;
*(dst_pixel + 1) = (unsigned int)color1.a << 24 | (unsigned int)color1.r << 16 | (unsigned int)color1.g << 8 | (unsigned int)color1.b;
*(dst_pixel + 2) = (unsigned int)color2.a << 24 | (unsigned int)color2.r << 16 | (unsigned int)color2.g << 8 | (unsigned int)color2.b;
*(dst_pixel + 3) = (unsigned int)color3.a << 24 | (unsigned int)color3.r << 16 | (unsigned int)color3.g << 8 | (unsigned int)color3.b;

dst_pixel += 4;
src_pixel += 4;
}

for(int idx = 0; idx < remaining_pixels; idx += 1){
color_data color0 = *src_pixel;
*(dst_pixel) = (unsigned int)color0.a << 24 | (unsigned int)color0.r << 16 | (unsigned int)color0.g << 8 | (unsigned int)color0.b;

dst_pixel += 1;
src_pixel += 1;
}

//######################
// move to next line
// and check end condition
//######################
dst_pixel_line += dst_w;
src_pixel_line += src_w;

if(dst_pixel_line > dst_pixel_last_line){ break; }
}

return;
}



//===============================================
// init the gl window
// not set name yet
//===============================================
// helper func prototype
static void event_get_kb(window_data* window, XEvent* event);
static void event_get_mouse_motion(window_data* window, XEvent* event);
static void event_get_mouse_click(window_data* window, XEvent* event);

int get_next_event(window_data* window){
XEvent event = {};
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
Window window_data = internal->X11_window;
Atom window_delete_signal = internal->WM_DELETE_WINDOW;

// reset signals
window->key_signal = 0;
window->mouse_motion = 0;
window->mouse_click = 0;
window->mouse_scroll = 0;

int w_last = window->w;
int h_last = window->h;

if(XPending(cpu_gl_display) <= 0){ return 0; }
XNextEvent(cpu_gl_display, &event);

if(event.type == DestroyNotify){
XDestroyWindowEvent* e = (XDestroyWindowEvent*) &event; // cast to correct type
if(e->window == window_data){ window->quit = 1; }
return 1;
}

if(event.type == ClientMessage){
XClientMessageEvent* e = (XClientMessageEvent*) &event; // cast to correct type
if((Atom)e->data.l[0] == window_delete_signal){
window->quit = 1; // cause quit code
}
return 1;
}

if(event.type == ConfigureNotify){
XConfigureEvent* e = (XConfigureEvent*) &event;
window->w = e->width;
window->h = e->height;
if(w_last != window->w || h_last != window->h){ window->resize_signal = 1; }
return 1;
}

if(event.type == KeyPress || event.type == KeyRelease){ event_get_kb(window, &event); return 1; }
if(event.type == MotionNotify){ event_get_mouse_motion(window, &event); return 1; }
if(event.type == ButtonRelease || event.type == ButtonPress){ event_get_mouse_click(window, &event); return 1; }

return 1;
}


static void event_get_kb(window_data* window, XEvent* event){
cpu_gl_internal_data* internal = (cpu_gl_internal_data*)window->data;
XKeyEvent* e = (XKeyEvent*) event;
int key_signal = (event->type == KeyPress) ? 1 : 0;
window->key_signal = 1;
int* key = internal->keycode_map[e->keycode];
if(key){ *key = key_signal; }
}


static void event_get_mouse_motion(window_data* window, XEvent* event){
XMotionEvent* e = (XMotionEvent*) event;
window->mouse_motion = 1;
window->mouse_x = e->x;
window->mouse_y = e->y;
}

static void event_get_mouse_click(window_data* window, XEvent* event){
int key_signal;
if(event->type == ButtonRelease){ key_signal = 0; }
if(event->type == ButtonPress){ key_signal = 1; }
XButtonEvent* e = (XButtonEvent*) event;

window->mouse_x = e->x;
window->mouse_y = e->y;

window->mouse_click = 1;
if(e->button == Button1){
window->mouse_click_left = key_signal;
return;
}
if(e->button == Button2){
window->mouse_click_middle = key_signal;
return;
}
if(e->button == Button3){
window->mouse_click_right = key_signal;
return;
}

if(e->button == Button4){ window->mouse_scroll_v = 1; window->mouse_scroll = 1; return; }
if(e->button == Button5){ window->mouse_scroll_v = 0; window->mouse_scroll = 1; return; }
}



//printf("1 %d %d \n", e->x, e->y);

//typedef struct {
//	int type;		/* of event */
//	unsigned long serial;	/* # of last request processed by server */
//	Bool send_event;	/* true if this came from a SendEvent request */
//	Display *display;	/* Display the event was read from */
//	Window window;	/* "event" window reported relative to */
//	Window root;	/* root window that the event occurred on */
//	Window subwindow;	/* child window */
//	Time time;		/* milliseconds */
//	int x, y;		/* pointer x, y coordinates in event window */
//	int x_root, y_root;	/* coordinates relative to root */
//	unsigned int state;	/* key or button mask */
//	char is_hint;		/* detail */
//	Bool same_screen;	/* same screen flag */
//} XMotionEvent;
//typedef XMotionEvent XPointerMovedEvent;

//typedef struct {
//	int type;		/* of event */
//	unsigned long serial;	/* # of last request processed by server */
//	Bool send_event;	/* true if this came from a SendEvent request */
//	Display *display;	/* Display the event was read from */
//	Window window;	/* "event" window it is reported relative to */
//	Window root;	/* root window that the event occurred on */
//	Window subwindow;	/* child window */
//	Time time;		/* milliseconds */
//	int x, y;		/* pointer x, y coordinates in event window */
//	int x_root, y_root;	/* coordinates relative to root */
//	unsigned int state;	/* key or button mask */
//	unsigned int button;	/* detail */
//	Bool same_screen;	/* same screen flag */
//} XButtonEvent;
//typedef XButtonEvent XButtonPressedEvent;
//typedef XButtonEvent XButtonReleasedEvent;

/*
#include <X11/Xlib.h>
#include <GL/gl.h>
#include <GL/glx.h>
#include <cassert>
#include <cstdio>

int main(){
    Display* display = XOpenDisplay(nullptr);
    assert(display);

    Window root = DefaultRootWindow(display);
    assert(root);

    GLint att[] = { GLX_RGBA, GLX_DEPTH_SIZE, 24, GLX_DOUBLEBUFFER, None };
    XVisualInfo* vi = glXChooseVisual(display, 0, att);
    assert(vi);

    XSetWindowAttributes swa;
    swa.colormap = XCreateColormap(display, root, vi->visual, AllocNone);
    swa.event_mask = ExposureMask | KeyPressMask;

    // create window with initial size 800 x 600
    Window window = XCreateWindow(display, root, 0, 0, 800, 600, 0, vi->depth, InputOutput, vi->visual, CWColormap | CWEventMask, &swa);
    XSelectInput(display, window, StructureNotifyMask | ResizeRedirectMask);
    XMapWindow(display, window);
    XFlush(display);

    // resize window to new size 400 x 300
    int result = XResizeWindow(display, window, 400, 300);
    printf("XResizeWindow  return value: %d\n", result);
    if (result == BadValue) printf("   bad value!!!\n");
    if (result == BadWindow) printf("   bad window!!!\n");

    XEvent event;
    XAnyEvent& ev = (XAnyEvent&)event;
    while (true)
    {
        XNextEvent(display, &event);

        if (ev.type == ResizeRequest)
        {
            XResizeRequestEvent& ev = (XResizeRequestEvent&)event;
            printf("request to resize to %d x %d\n", ev.width, ev.height);
        }

        XWindowAttributes xwa;
        XGetWindowAttributes(display, window, &xwa);
        printf("position: %d, %d     size: %d x %d\n", xwa.x, xwa.y, xwa.width, xwa.height);
    }
}


void
setSizeHint(Display* display, Window window, int minWidth, int minHeight, int maxWidth, int maxHeight){
  XSizeHints hints = {};
  if(minWidth > 0 && minHeight > 0) hints.flags |= PMinSize;
  if(maxWidth > 0 && maxHeight > 0) hints.flags |= PMaxSize;

  hints.min_width = minWidth;
  hints.min_height = minHeight;
  hints.max_width = maxWidth;
  hints.max_height = maxHeight;

  XSetWMNormalHints(display, window, &hints);
}


Status 
toggleMaximize(Display* display, Window window) 
{  
    XClientMessageEvent ev = {};
    Atom wmState = XInternAtom(display, "_NET_WM_STATE", False);
    Atom maxH  =  XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    Atom maxV  =  XInternAtom(display, "_NET_WM_STATE_MAXIMIZED_VERT", False);

    if(wmState == None) return 0;

    ev.type = ClientMessage;
    ev.format = 32;
    ev.window = window;
    ev.message_type = wmState;
    ev.data.l[0] = 2; // _NET_WM_STATE_TOGGLE 2 according to spec; Not defined in my headers
    ev.data.l[1] = maxH;
    ev.data.l[2] = maxV;
    ev.data.l[3] = 1;

    return XSendEvent(display, DefaultRootWindow(display), False,
                      SubstructureNotifyMask,
                      (XEvent *)&ev);
}
*/


#endif

