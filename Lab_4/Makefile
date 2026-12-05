CFLAGS ?= -std=c11 -O2 -Wall -Wextra

ifeq ($(OS),Windows_NT)
    EXE := .exe
    EXT := dll
    LIB_CFLAGS := -DBUILD_LIBRARY
    LINK_IMPL1 := ./libimpl1.dll
else
    EXT := so
    LIB_CFLAGS := -fPIC
    LINK_IMPL1 := -L. -limpl1 -Wl,-rpath,'$$ORIGIN'
    LOADER_LIBS := -ldl
endif

IMPL1 := libimpl1.$(EXT)
IMPL2 := libimpl2.$(EXT)

.PHONY: all
all: program1$(EXE) program2$(EXE)

$(IMPL1): impl1.c contracts.h convert_digits.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_CFLAGS) $(LDFLAGS) -shared -o $@ $<

$(IMPL2): impl2.c contracts.h convert_digits.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LIB_CFLAGS) $(LDFLAGS) -shared -o $@ $<

program1$(EXE): program1.c console.c console.h contracts.h convert_digits.h $(IMPL1)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ program1.c console.c $(LINK_IMPL1)

program2$(EXE): program2.c console.c console.h contracts.h convert_digits.h | $(IMPL1) $(IMPL2)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ program2.c console.c $(LOADER_LIBS)