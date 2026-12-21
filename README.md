# libstrangle

[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue.svg)](COPYING)

My fork of libstrangle, a frame rate limiter for Linux, with a dlsym fix.

![An OpenGL app with Mesa's frame-rate graph: about 1,150 fps uncapped, and a flat 60 fps under strangle 60](screenshots/frame-cap.png)

## Usage
Cap the FPS (frames per second) of a chosen game by using the included script `strangle`
Example:
```
strangle 60 /path/to/game
```
Run `strangle --help` for full usage info
### Steam
You can use this with Steam by right-clicking on a game in your library and selecting Properties and then SET LAUNCH OPTIONS... under the General tab. In the input box type:
`strangle <somenumber> %command%`
### Laptops
On laptops you can specify an alternative framerate cap when running on battery power with the `STRANGLE_FPS_BATTERY` env var or by using the `<fps>:<battery_fps>` syntax with the strangle script.
Example:
```
strangle 60:30 /path/to/game
```
### Vsync
Vertical sync can be controlled by setting the `STRANGLE_VSYNC` environment variable or with the `-v` or `--vsync` command line options. Beware that OpenGL and Vulkan work differently on the same values:

**OpenGL**
* -1 - Adaptive sync (unconfirmed if this actually works)
* 0 - Force off
* 1 - Force on
* n - Sync to refresh rate / n.

**Vulkan**
* 0 - Force off
* 1 - Mailbox mode. Vsync with uncapped framerate.
* 2 - Traditional vsync with framerate capped to refresh rate.
* 3 - Adaptive vsync with tearing at low framerates.

Examples:
```
strangle -v 1 /path/to/game
STRANGLE_VSYNC=2 strangle /path/to/game
STRANGLE_VSYNC=1 strangle 40 /path/to/game
```
### Options
Run `strangle --help` to see command line options.<br />
Strangle can also be controlled with the following environment variables:

| ENV VAR                                | Value | Explanation |
| ---                                    | ---   | ---:        |
| STRANGLE_FPS                           | &lt;decimal&gt; | Maximum framerate. 0 to disable. Any positive value to enable |
| STRANGLE_FPS_BATTERY                   | &lt;decimal&gt; | Maximum framerate when running on battery power |
| STRANGLE_VSYNC                         | &lt;int&gt;  | See the above section on v-sync |
| STRANGLE_GLFINISH                      | 0 or 1 | Forces glFinish() to run after every frame (OpenGL only) |
| STRANGLE_PICMIP                        | -16 to 16 | Mip-map LoD bias. Negative values will increase texture sharpness (and aliasing). Positive values will increase texture blurriness |
| STRANGLE_AF                            | 1 to 16 | Anisotropic filtering level. Improves sharpness of textures viewed at an angle (Vulkan only) |
| STRANGLE_TRILINEAR                     | 0 or 1 | Force trilinear filtering (Vulkan only) |
| STRANGLE_RETRO                         | 0 or 1 | Disables linear texture filtering. Makes textures look blocky. (Vulkan only) |
| STRANGLE_NODLSYM                       | 0 or 1 | Disables the hooking of dlsym |
| STRANGLE_VKONLY                        | 0 or 1 | Stops strangle's OpenGL libs from loading |
| ENABLE_VK_LAYER_TORKEL104_libstrangle  | 0 or 1 | Enables the implicit Vulkan layer |
| DISABLE_VK_LAYER_TORKEL104_libstrangle | 0 or 1 | Disables the implicit Vulkan layer |
### Experimental stuff
![Mip map lod bias example](screenshots/picmip_quake.png)*vkQuake with `STRANGLE_PICMIP=1337`*

You can adjust the mipmap lod bias in both opengl and vulkan with the environment variable `STRANGLE_PICMIP`. A higher value means blurrier textures. A negative value could make textures crisper.
### Notice
Might crash if used together with other libs that hijack dlsym, such as Steam Overlay. It seems to work with Steam Overlay when placed at the end of LD_PRELOAD for some reason.

## Building
Typically you'll use these commands to build the program
```
make
make check
sudo make install
```

`make check` runs a small 64-bit and 32-bit program under the library.

**Debian**, **Ubuntu** and derivates may need some or all of these packages:
```
gcc-multilib
g++-multilib
libx11-dev
mesa-common-dev
```

**OpenSUSE** needs these packages:
```
glibc-devel-32bit
gcc
gcc-32bit
```

### Addendum
All credit goes to [torkel104](https://gitlab.com/torkel104/libstrangle) for creating this (mirrored on GitHub as [milaq/libstrangle](https://github.com/milaq/libstrangle)).  
It is however, extremely outdated, and I needed it for my games.

The error that appeared was this:  
`symbol lookup error: /usr/local/lib/libstrangle/lib64/libstrangle.so: undefined symbol: __libc_dlsym`  

This error appeared without the **STRANGLE_VKONLY** option, on OpenGL games.  

I managed to track down the issue to this file:

```commandline
[mattfor@ZenDen /usr/local/src/libstrangle]$ rg __libc_dlsym
src/opengl/real_dlsym.c
27:extern void* __libc_dlsym( void* handle, const char* name );
34:		the_real_dlsym = __libc_dlsym( libdl, "dlsym" );
```

```cpp
#define _GNU_SOURCE

#include "real_dlsym.h"

#include <stdlib.h>
#include <dlfcn.h>

extern void* __libc_dlsym( void* handle, const char* name );

void* real_dlsym( void* handle, const char* name )
{
	static void *(*the_real_dlsym)( void*, const char* );
	if ( the_real_dlsym == NULL ) {
		void* libdl = dlopen( "libdl.so", RTLD_NOW | RTLD_LOCAL );
		the_real_dlsym = __libc_dlsym( libdl, "dlsym" );
	}

	return the_real_dlsym( handle, name );
}
```

And I overhauled the code to: 
```cpp
#define _GNU_SOURCE

#include "real_dlsym.h"
#include <stdlib.h>
#include <dlfcn.h>

void* real_dlsym(void* handle, const char* name)
{
    static void *(*the_real_dlsym)(void*, const char*);
    if (the_real_dlsym == NULL) 
    {
        void* libdl = dlopen("libdl.so.2", RTLD_NOW | RTLD_LOCAL);
        if (!libdl)
        {
        	return NULL;
        }

        // The version differs per architecture. A plain dlsym() here would call our own hook again, without end.
        static const char* const versions[] = { "GLIBC_2.34", "GLIBC_2.2.5", "GLIBC_2.0", "GLIBC_2.17" };
        for (size_t i = 0; !the_real_dlsym && i < sizeof(versions) / sizeof(versions[0]); i++)
        {
        	the_real_dlsym = (void* (*)(void*, const char*)) dlvsym(libdl, "dlsym", versions[i]);
        }
    }

    return the_real_dlsym ? the_real_dlsym(handle, name) : NULL;
}
```

The lookup by version matters for 32-bit programs: with a plain `dlsym` there, the hook called itself without end and each program that uses `dlsym` crashed.

Now everything works!

## License

GPL-3.0, see [COPYING](COPYING). By [MattFor](https://github.com/MattFor), forked from [torkel104/libstrangle](https://gitlab.com/torkel104/libstrangle).
