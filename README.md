# rast
C++ CPU-based 3d renderer

Does full rasterization on the CPU on a single thread. I built this to learn about standard rendering maths after writting a ray-tracer in C, and to learn about C++. Unfortunately I could never implement all of the things I wanted to do.

requirement : SDL2

building on windows from ucrt64 requires :
```
- SDL2.dll
- libgcc_s_seh-1.dll
- libstdc++-6.dll
- libwinpthread-1.dll
```
| | |
|---|---|
| ![2](./gallery/rst_utah_teapot.png) | ![1](./gallery/rst_hugemodel.png) |
| ![3](./gallery/rst_fixfloatvalue.png) | ![4](./gallery/textuiUTF.png) |