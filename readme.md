# ZERO libraries

Zero aims to be the solution to this common question...

> "How can I simply put a pixel on the screen?"

...by gathering different implementations, depending on the platform, language
or technology you want to use, using a common and extremely simple [API](https://github.com/feiss/zero#api).

It can be used as a learning tool for children, a testbed to implement
classic or new CG routines, experiment, make apps or games, for example.

It is **deeply** inspired by the old Demoscene library **TinyPTC** by Gaffer.


# Current implementations

C | Backend | OS / platform
-----|-------------|--------------
[PNG](https://github.com/feiss/zero/tree/master/src/c/png) | Writes frames to PNG files | Windows, Linux, macOS
[wingdi](https://github.com/feiss/zero/tree/master/src/c/wingdi) | Windows GDI | Windows
[wingl](https://github.com/feiss/zero/tree/master/src/c/wingl) | Windows OpenGL | Windows
[sdl2](https://github.com/feiss/zero/tree/master/src/c/sdl2) | SDL2 window | Windows, Linux, macOS (SDL2 required)
[linuxx11](https://github.com/feiss/zero/tree/master/src/c/linuxx11) | Linux X11 | Linux (X11)
[linuxgl](https://github.com/feiss/zero/tree/master/src/c/linuxgl) | Linux OpenGL | Linux (GLFW + OpenGL)
[linuxfb](https://github.com/feiss/zero/tree/master/src/c/linuxfb) | Linux Framebuffer | Linux (fbdev)

Javascript | Backend | OS / platform
-----|-------------|--------------
[canvas](https://github.com/feiss/zero/tree/master/src/js/canvas) | HTML canvas | Any browser (Windows, Linux, macOS)
[webgl](https://github.com/feiss/zero/tree/master/src/js/webgl) | HTML WebGL | Any WebGL browser (Windows, Linux, macOS)

Rust | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/rust/png) | Writes frames to PNG files | Windows, Linux, macOS
[wingdi](https://github.com/feiss/zero/tree/master/src/rust/wingdi) | Windows GDI | Windows
[sdl2](https://github.com/feiss/zero/tree/master/src/rust/sdl2) | SDL2 window | Windows, Linux, macOS (SDL2 required)

Go | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/go/png) | Writes frames to PNG files | Windows, Linux, macOS
[wingdi](https://github.com/feiss/zero/tree/master/src/go/wingdi) | Windows GDI | Windows

Python | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/python/png) | Writes frames to PNG files | Windows, Linux, macOS
[tkinter](https://github.com/feiss/zero/tree/master/src/python/tkinter) | Tkinter window | Windows, Linux, macOS (Tk required)
[sdl2](https://github.com/feiss/zero/tree/master/src/python/sdl2) | SDL2 window | Windows, Linux, macOS (SDL2 required)

C# | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/csharp/png) | Writes frames to PNG files | Windows, Linux, macOS (.NET)
[winforms](https://github.com/feiss/zero/tree/master/src/csharp/winforms) | Windows Forms window | Windows
[sdl2](https://github.com/feiss/zero/tree/master/src/csharp/sdl2) | SDL2 window | Windows, Linux, macOS (SDL2 required)

Objective-C | Backend | OS / platform
-----|-------------|--------------
[macos](https://github.com/feiss/zero/tree/master/src/objc/macos) | Cocoa window | macOS
[sdl2](https://github.com/feiss/zero/tree/master/src/objc/sdl2) | SDL2 window | Windows, Linux, macOS (SDL2 required)

Swift | Backend | OS / platform
-----|-------------|--------------
[cocoa](https://github.com/feiss/zero/tree/master/src/swift/cocoa) | Cocoa window | macOS

C++ | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/cpp/png) | Writes frames to PNG files | Windows, Linux, macOS
[sdl2](https://github.com/feiss/zero/tree/master/src/cpp/sdl2) | SDL2 window | Windows, Linux, macOS (SDL2 required)
[opengl](https://github.com/feiss/zero/tree/master/src/cpp/opengl) | OpenGL window | Windows, Linux, macOS (GLFW + GLEW required)
[vulkan](https://github.com/feiss/zero/tree/master/src/cpp/vulkan) | Vulkan window | Windows, Linux, macOS (Vulkan required)

TypeScript | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/typescript/png) | Writes frames to PNG files | Windows, Linux, macOS

Java | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/java/png) | Writes frames to PNG files | Windows, Linux, macOS

Zig | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/zig/png) | Writes frames to PNG files | Windows, Linux, macOS
[sdl2](https://github.com/feiss/zero/tree/master/src/zig/sdl2) | SDL2 window | Windows, Linux, macOS (SDL2 required)

Lua | Backend | OS / platform
-----|-------------|--------------
[love](https://github.com/feiss/zero/tree/master/src/lua/love) | LÖVE window | Windows, Linux, macOS (LÖVE required)

V | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/v/png) | Writes frames to PNG files | Windows, Linux, macOS

Kotlin | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/kotlin/png) | Writes frames to PNG files | Windows, Linux, macOS

Assembly | Backend | OS / platform
-----|-------------|--------------
[x64-windows](https://github.com/feiss/zero/tree/master/src/asm/x64-windows) | Writes frames to PNG files | Windows (x86-64)

Jai | Backend | OS / platform
-----|-------------|--------------
[png](https://github.com/feiss/zero/tree/master/src/jai/png) | Writes frames to PNG files | Windows, Linux, macOS


Try the interactive chooser in [`web/`](web/) to pick a language + OS + backend and get the library, example code and compile instructions.


## Contributions

PRs are very very welcomed. It would be really great to convert this in a bible of how to put pixels in all architectures and languages, and that's something near impossible for a single person (at least for myself).

Corrections and suggestions are very welcomed too. I'm not an expert in this field and I already assume I'm making lots of mistakes.

Anybody trying to add an implementation should try to adhere to the [KISS](https://en.wikipedia.org/wiki/KISS_principle) principle. Specially, I'd like to:

* Keep the external dependencies to a minimum, or none. The ideal usage of
the library should be a single include.

* Do not make it too generic, full of options and supporting many pixel formats.
We are only targeting typical RGB(A) and Indexed color modes, 8 bits per component.



## API

* `zero_open (target, width, height, depth, scale)`
* `zero_update (framebuffer, palette)`
* `zero_events(handler)`
* `zero_close()`

### `zero_open (target, width, height, depth, scale)`

Opens or initializes a window with specific properties.

#### target
Depending on the implementation used, `target` has different meanings.
For example, in Javascript it means a DOM selector;
in windows GDI it means the title of the window to create;
in png means a file name, etc.

#### width, height

Dimensions of the image, in pixels.

#### depth

- **1** for indexed images (that need a palette)
- **3** for RGB images
- **4** for RGBA (not supported in all implementations)

#### scale

Multiplier of `width` and `height`, which affects the dimensions of the output (window, canvas, image file, ...).
So if you set `scale` to 2, the window/canvas/image size will be the double of your frame size.



### `zero_update (framebuffer, palette)`

Sends the frame data (and optional color palette) to the window.

#### framebuffer

Pointer to the image buffer. No checks are done about the format of the buffer content.

#### palette

If `depth` is set to **1**, a palette (array of R,G,B items) must be passed.
Otherwise, this value is ignored.

### `zero_close ()`

Closes the window, freeing resources.

### `zero_events(handler(type, param1, param2) )`

Registers a function callback that will be called whenever an event occur. The `handler` must be a function that takes 3 parameters:

* `type` a number with the event type code. See next table for a reference of the constant codes you can use.
* `param1` and `param2` are two numeric parameters which meaning depends on the even type:

type code | param1 meaning | param2 meaning
----------|----------|-----------
RESIZE  | new window width   | height 
KEY_DOWN | key code   | modifiers bitfield
KEY_UP |  key code  |  modifiers bitfield 
MOUSE_DOWN |  button  | modifiers bitfield  
MOUSE_UP |  button  | modifiers bitfield 
MOUSE_MOVE |  x  | y 
MOUSE_ENTER |  none   |  none
MOUSE_LEAVE |  none   |  none 


# Examples

They are mostly in pseudocode because it could be written in any of the languages supported by the library, just adapting it to the idiosyncrasies of the language.

### Noise

This example produces an animated random noise. In pseudocode:

```pascal
framebuffer = array of 320 x 200 x 4 bytes
zero_open("Noise app", 320, 200, 4, 1)
while True do:
  for i in framebuffer.length do:
    framebuffer[i] = random(0, 255)
  zero_update(framebuffer, NIL)
```

In C:

```c
#include "zero.h"
void main(){
  unsigned char framebuffer[320 * 200 * 4];
  zero_open("Noise app", 320, 200, 4, 1);
  while(1){
    for (int i = 0; i < 320 * 200 * 4; i++){
      framebuffer[i] = rand() % 255;
    }
    zero_update(framebuffer, NULL);
  }
}

```


### Drawing
This is a basic pseudocode example of a whole functional drawing program in a 500x500 window/canvas for drawing with mouse, and quits with any key:

```pascal
run = true
drawing = false
framebuffer = array of 500 x 500 x 4 bytes

function PROCESS_EVENTS(event_type, param1, param2)
  case of event_type is:
    KEY_DOWN: run = false
    MOUSE_DOWN: drawing = true
    MOUSE_UP: drawing = false
    MOUSE_MOVE: if drawing is true then:
      idx = (param2 * 500 + param1) * 4  // get position in framebuffer
      framebuffer[idx] = 255  // paint pixel with red


function MAIN
  zero_open("Drawing program", 500, 500, 4, 1)
  zero_events(PROCESS_EVENTS)
  while run is true do:
    zero_update(framebuffer, NIL)
  zero_close()
```
(you can check out the [Linux OpenGL implementation](https://github.com/feiss/zero/blob/master/src/c/linuxgl/examples/paint.c))
