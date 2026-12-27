PROJECT = pmserver
DESCRIPTION = tests
DIRS = win32
IMPORTS =                F_DbgInit        PMDEBUG.1, &
                F_DbgPrint       PMDEBUG.5, &
                F_DbgCtxEnterf   PMDEBUG.15, &
                F_DbgCtxExitf    PMDEBUG.16, &
                GocaInit         GOCA, &
                GocaParseStream  GOCA, &
                Gre32Entry3 GRE, &
                Gre32Entry4 GRE, &
                Gre32Entry5 GRE, &
                Gre32Entry6 GRE, &
                Gre32Entry7 GRE, &
                Gre32Entry8 GRE


!ifndef TARGETBLD
SRCDIR  = $(MYDIR)
!else
SRCDIR  = $(MYDIR)..$(SEP)
ADD_COPT = -bt=nt
!endif

ADD_COPT += -bm -i=$(SRCDIR) &
                -i=$(SRCDIR)..$(SEP)goca &
                -i=$(SRCDIR)..$(SEP)include &
                -i=$(SRCDIR)..$(SEP)..$(SEP)..$(SEP)include

!include $(%ROOT)tools/mk/build.mk

.cpp: $(SRCDIR)

.c: $(SRCDIR)
