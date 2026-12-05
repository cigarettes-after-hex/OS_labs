#include "console.h"
#include "contracts.h"

#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
typedef HMODULE LibraryHandle;
#else
#include <dlfcn.h>
typedef void *LibraryHandle;
#endif

struct Library {
    LibraryHandle handle;
    GcdFunction *gcd;
    ConvertFunction *convert;
};

static void close_library(LibraryHandle handle)
{
#ifdef _WIN32
    FreeLibrary(handle);
#else
    dlclose(handle);
#endif
}

static struct Library load_library(int number)
{
    struct Library library = {0};

#ifdef _WIN32
    const char *path = number == 1 ? ".\\libimpl1.dll" : ".\\libimpl2.dll";
    library.handle = LoadLibraryA(path);
#else
    const char *path = number == 1 ? "./libimpl1.so" : "./libimpl2.so";
    library.handle = dlopen(path, RTLD_NOW | RTLD_LOCAL);
#endif
    if (library.handle == NULL) {
        console_error("Cannot load implementation library");
        return library;
    }

#ifdef _WIN32
    library.gcd = (GcdFunction *)(void (*)(void))GetProcAddress(library.handle, "gcd");
    library.convert = (ConvertFunction *)(void (*)(void))GetProcAddress(library.handle, "convert");
#else
    library.gcd = (GcdFunction *)dlsym(library.handle, "gcd");
    library.convert = (ConvertFunction *)dlsym(library.handle, "convert");
#endif
    if (library.gcd == NULL || library.convert == NULL) {
        close_library(library.handle);
        library.handle = NULL;
        console_error("Implementation library is missing gcd or convert");
    }

    return library;
}

int main(void)
{
    int current = 1;
    struct Library library = load_library(current);
    if (library.handle == NULL) {
        return 1;
    }

    int command, a, b;
    int input;
    int output = 0;
    while ((input = read_command(&command, &a, &b)) > 0) {
        switch (command) {
        case 0: {
            int next = current == 1 ? 2 : 1;
            struct Library new_library = load_library(next);
            if (new_library.handle != NULL) {
                close_library(library.handle);
                library = new_library;
                current = next;
                output = print_result(current == 1 ? "Implementation 1" : "Implementation 2");
            }
            break;
        }
        case 1:
            output = print_number(library.gcd(a, b));
            break;
        case 2:
            output = print_result(library.convert(a));
            break;
        }

        if (output < 0) {
            break;
        }
    }

    close_library(library.handle);
    return input < 0 || output < 0;
}