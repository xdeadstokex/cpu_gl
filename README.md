# cpu_gl
- A wrapper libs in C mainly to allow fully control a window and it's framebuffer, only use cpu
- Why rely on gpus when almost every app nowaday can be running solely on cpu ? with the benifit of control everything and ease of dev, no such bs opengl, vulkan,... for a simple apps, even games.

# Goal
- Currently, this only support X11 on linux, future goal will include win32 api in window as a priority, may consider wayland or macos support but will not guarantee.

# Demo
https://github.com/user-attachments/assets/9f6914b8-e8c6-4d26-9d19-153980c6f6f1

# How to compile:
- X11 (linux):
~~~txt
include the header in your program
compile with these flags: -lX11 -lXext -lm
example: gcc -o main example_code.c -lX11 -lXext -lm
~~~

# How to use:
- There is an example_code.c, compile it (use correctly the compile flag of your tagret platform).
- That example will cover all basic usage of cpu_gl, for all usage, please refer to the api section inside cpu_gl.

# How to help this project:
- Any suggestion or pr is appreaciated, but you must declare clearly why and given a visual, working code (if pr).
- Can use this project freely, whatever purpose that suit you.
