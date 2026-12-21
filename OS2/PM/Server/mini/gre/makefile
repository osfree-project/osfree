#
# A Makefile for gre.dll
# (c) osFree project
#

PROJECT      = gre
DESCRIPTION  = FreePM gre
TARGET_CLASS = LIBRARY
SOURCES      = gre Fs_dc Fs_arc Fs_line Fs_bitmaps Fs_winpointers Fs_strings &
               Fs_area Fs_path Fs_polygon Fs_region Fs_clip Fs_xformstate &
               Fs_palette Fs_inkpath Fs_aviop

!ifndef TARGETBLD
SRCDIR  = $(MYDIR)
OPTIONS = manyautodata,
!else
SRCDIR  = $(MYDIR)..$(SEP)
ADD_COPT += -bt=nt
!endif

IMPORTS = F_DbgPrint       PMDEBUG.5, &
          F_DbgCtxEnterf   PMDEBUG.15, &
          F_DbgCtxExitf    PMDEBUG.16

EXPORTS =       Gre32Entry2, &
                Gre32Entry3, &
                Gre32Entry4, &
                Gre32Entry5, &
                Gre32Entry6, &
                Gre32Entry7, &
                Gre32Entry8, &
                Gre32Entry9, &
                Gre32Entry10

ADD_COPT     += -sg -of+ -bd -5s -bm -fp5 -ei -i=$(SRCDIR) &
                          -i=$(SRCDIR)..$(SEP)include &
                          -i=$(SRCDIR)..$(SEP)..$(SEP)..$(SEP)include


ADD_LINKOPT  = segment   type DATA nonshared
NOLIBS       = 1
DLLOPT       = initinstance terminstance
OPTIONS     += caseexact



!include $(%ROOT)tools/mk/build.mk

.cpp: $(SRCDIR)
