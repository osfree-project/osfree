# Open Watcom build of the GOCA parser tests (wmake).
#
#   wmake -f makefile.wat os2     32-bit OS/2 console executable  (default)
#   wmake -f makefile.wat nt      Win32 console executable (compile check)
#   wmake -f makefile.wat clean
#
# Run wmake from this directory.  UP points at the directory holding the
# production sources and headers; override it if they live elsewhere:
#   wmake -f makefile.wat UP=c:\devl\osfree\OS2\PM\Server\mini\goca os2
#
# Only authentic headers are used: test_goca_orders.cpp includes the real
# F_platform.h / F_goca.h / pmddi.h / pmddim.h / pmord.h / F_debug.h of the
# tree.  With GOCA_TEST_USE_MOCK the thunk macros of the real pmddim.h stay
# active and goca_test_mock.h implements the Gre32Entry2..10 entry points
# they expand to (dispatch on the NGre* ordinal); without the define the
# calls link to the production Gre32EntryN dispatch, exactly as in the
# server build.  No stub directory, no shadowing, no #undef anywhere -
# see README.md.
#
# ow_vsnprintf.c is linked in on purpose: on an Open Watcom installation
# whose C library lacks vsnprintf it provides the function goca_parser.cpp
# needs (GocaTrace); where the library already has one, the linker simply
# prefers this object and never pulls the library module.

UP     = ..\..\upload
CC     = wpp386
CFLAGS = -q -mf -bm -j -d1 -dGOCA_TEST_USE_MOCK -i=$(UP)
OBJS   = test_goca_orders.obj ow_vsnprintf.obj
LINKF  = op q file {test_goca_orders.obj ow_vsnprintf.obj} name goca_orders_test.exe

all: os2 .symbolic

test_goca_orders.obj: test_goca_orders.cpp goca_test_mock.h ow_vsnprintf.c &
                      $(UP)\goca_parser.cpp $(UP)\goca_parser.hpp &
                      $(UP)\F_platform.h $(UP)\F_winos2.h $(UP)\F_goca.h &
                      $(UP)\F_gocaerr.h $(UP)\F_debug.h $(UP)\pmord.h &
                      $(UP)\pmddi.h $(UP)\pmddim.h
    $(CC) -bt=os2 $(CFLAGS) -fo=test_goca_orders.obj test_goca_orders.cpp

ow_vsnprintf.obj: ow_vsnprintf.c
    wcc386 -q -mf -bm -d1 -bt=os2 -fo=ow_vsnprintf.obj ow_vsnprintf.c

os2: $(OBJS) .symbolic
    wlink $(LINKF) system os2v2

nt: .symbolic
    $(CC) -bt=nt $(CFLAGS) -fo=test_goca_orders.obj test_goca_orders.cpp
    wcc386 -q -mf -bm -d1 -bt=nt -fo=ow_vsnprintf.obj ow_vsnprintf.c
    wlink $(LINKF) system nt

clean: .symbolic
    -del test_goca_orders.obj ow_vsnprintf.obj goca_orders_test.exe
