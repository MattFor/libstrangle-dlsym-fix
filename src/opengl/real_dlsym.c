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
