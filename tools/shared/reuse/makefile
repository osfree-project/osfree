# tools/shared/reuse/makefile
# $Id: makefile,v 1.3 2004/08/21 14:49:03 prokushev Exp $
#

!ifeq %OS OS2
defs = $(%WATCOM)$(SEP)h$(SEP)os2
!endif
!ifeq %OS WIN32
defs = $(%WATCOM)$(SEP)h$(SEP)nt
!endif
!ifeq %OS DOS
defs = $(%WATCOM)$(SEP)h$(SEP)dos
!endif
!ifeq %OS LINUX
defs = $(%WATCOM)$(SEP)lh
!endif


ADD_COPT  += -i=$(MYDIR)..$(SEP)..$(SEP)include
TARGET_CLASS = LIBRARY
LIBS = dep5 toml git path omf res ccl git spdx ccl

!include $(%ROOT)tools/mk/build.mk

ADD_COPT += -i=$(defs)
