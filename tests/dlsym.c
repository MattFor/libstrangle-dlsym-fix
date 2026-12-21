// Exits 0 when dlsym still finds a libc function under the preloaded hook.
#include <dlfcn.h>
#include <stdio.h>

int main(void)
{
    int (*p)(const char*) = (int (*)(const char*)) dlsym(RTLD_DEFAULT, "puts");
    return p && p("dlsym works") >= 0 ? 0 : 1;
}
