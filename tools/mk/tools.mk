# tools/mk/tools.mk
# make macros
# for building tools
#

!ifndef __tools_mk__
!define __tools_mk__

32_BITS  = 1

#-------------------------------------------------------------
# Undefine empty macros passed via command line
#-------------------------------------------------------------

!ifdef PLATFORM
#!message build.mk: PLATFORM is [$(PLATFORM)], undefining
!ifeq PLATFORM
#!message Undefining PLATFORM
!undef PLATFORM
!endif
!ifndef PLATFORM
#!message build.mk: PLATFORM not defined now
!else
#!message build.mk: PLATFORM still defined
!endif
!endif


PLATFORM = host$(SEP)$(%HOST)$(SEP)

!ifndef DEST
DEST    = $(PLATFORM)bin
!endif

!include $(%ROOT)/tools/mk/all.mk
# Building tools for OS/2 on Linux
# system os2v2   
# -bt=os2v2 -d__OS2__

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

ADD_COPT += -i=. -i=$(%ROOT)include -i=$(defs) $(DEFINES)

# Building tools for Linux
# -dUNIX
!ifeq UNIX TRUE
OS       = UNIX
NO_DESCRIPTION = # option description "str" is not valid when build target is Linux.
ADD_LINKOPT    += system linux
ADD_COPT       += -i=$(%WATCOM)$(SEP)lh
!endif

!ifeq DLL 1
!ifeq %OS WIN32
ADD_LINKOPT    += system nt_dll
!endif
!ifeq %OS WIN64
ADD_LINKOPT    += system nt_dll
!endif
!endif

# The variable DEFINES is to append more compiler defines and switches from a singular makefile
# because add_copt is overwritten in this file.
CLEAN_ADD = *.c *.h

!ifndef TARGETS
!ifeq DLL 1
TARGETS  = $(PATH)$(PROJ).dll
!else
TARGETS  = $(PATH)$(PROJ).exe
!endif
!endif

!ifeq DLL 1
$(PATH)$(PROJ).dll: $(PATH)$(PROJ).lnk
!else
$(PATH)$(PROJ).exe: $(PATH)$(PROJ).lnk
!endif

$(PATH)$(PROJ).lnk: $(OBJS) $(ADDLIBS) $(MYDIR)makefile
 @%create $^@
!ifeq DLL 1
 @%append $^@ NAME $^*.dll
!else
 @%append $^@ NAME $^*.exe
!endif
#!ifeq UNIX TRUE
# @%append $^@ debug dwarf all
#!endif
!ifdef STACKSIZE
 @%append $^@ OPTION ST=$(STACKSIZE)
!endif
!ifdef ALIAS
 @%append $^@ ALIAS $(ALIAS)
!endif
!ifndef UNIX
!ifndef NO_DESCRIPTION
 @%append $^@ OPTION DESCRIPTION '$(FILEVER)  $(DESC)'
!endif
!endif
 @%append $^@ OPTION MAP=$^*.wmp
 $(ADDFILES_CMD)
!ifdef EXPORTS
 @%append $^@ EXPORT $(EXPORTS)
!endif
!ifdef IMPORTS
 @%append $^@ IMPORT $(IMPORTS)
!endif

!endif
