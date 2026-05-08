# cpu_gl
- A wrapper libs in C mainly to allow fully control a window and it's framebuffer, only use cpu
- Why rely on gpus when almost every app nowaday can be running solely on cpu ? with the benifit of control everything and ease of dev, no such bs opengl, vulkan,... for a simple apps, even games.

# Goal
- Currently, this only support X11 on linux, future goal will include win32 api in window as a priority, may consider wayland or macos support but will not guarantee.

# How to compile:
~~~txt
X11 (linux):
include the header in your program
compile with these flags: -lX11 -lXext -lm
example will be provided in test folders. 
~~~

# How to use:
will be update later.

# How to help this project:
- Any suggestion or pr is appreaciated, but you must declare clearly why and given a visual, working code (if pr).
- Can use this project freely, whatever purpose that suit you.
