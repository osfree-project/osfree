#
# This is for this file to be not included twice
#
!ifndef __port_mk__
!define __port_mk__

!ifndef __build_mk__
!include $(%ROOT)/tools/mk/all.mk
!endif

prep: .symbolic
!ifeq PORT_TYPE wget
 $(verbose)if not exist $(PORT_FLAG) $(verbose)$(MAKE) $(MAKEOPT) prep_wget
!else ifeq PORT_TYPE git
 $(verbose)if not exist $(PORT_FLAG) $(verbose)$(MAKE) $(MAKEOPT) prep_git
!else ifeq PORT_TYPE svn
 $(verbose)if not exist $(PORT_FLAG) $(verbose)$(MAKE) $(MAKEOPT) prep_svn
!endif

patch: .symbolic
 $(verbose)$(SAY) PATCH    $(PORT_NAME) $(LOG)
!ifeq %HOST linux
 $(verbose)if [ -f $(MYDIR)patches$(SEP)fixcase.cmd ]; then &
    $(CD) $(PORT_BASE) && $(REXX) $(MYDIR)patches$(SEP)fixcase.cmd $(PORT_BASE) $(BLACKHOLE); fi
!else
 $(verbose)if exist $(MYDIR)patches$(SEP)fixcase.cmd &
  @$(CD) $(PORT_BASE) && $(REXX) $(MYDIR)patches$(SEP)fixcase.cmd $(PORT_BASE) $(BLACKHOLE)
!endif
!ifeq %HOST win32
 $(verbose)$(MDHIER) $(PATH)
!ifneq UNIX2DOS no
 $(verbose)for %i in ($(PORT_PATCHES)) do $(verbose)unix2dos -q -f -n $(MYDIR)patches$(SEP)%i $(PATH)%i
 $(verbose)for %i in ($(PORT_PATCHES)) do $(verbose)$(CD) $(PORT_BASE) && $(verbose)$(%PATCH) -s -p1 <$(PATH)%i
!else
 $(verbose)for %i in ($(PORT_PATCHES)) do $(verbose)$(CD) $(PORT_BASE) && $(verbose)$(%PATCH) -s -p1 <$(MYDIR)patches$(SEP)%i
!endif
!else
 for %i in ($(PORT_PATCHES)) do $(CD) $(PORT_BASE) && $(%PATCH) -f -s -p1 <$(MYDIR)patches$(SEP)%i
!endif

prep_wget: .symbolic
 $(verbose)$(SAY) PREP     $(PORT_NAME) $(LOG)
 $(verbose)$(%WGET) -q --no-check-certificate $(PORT_URL) -O $(%TMP)$(SEP)qw.zip
 $(verbose)$(MDHIER) $(PORT_BASE)
 $(verbose)unzip -q -o $(%TMP)$(SEP)qw.zip -d $(PORT_BASE)
 $(verbose)$(DC) $(%TMP)$(SEP)qw.zip
 $(verbose)if exist $(MYDIR)patches $(verbose)$(MAKE) $(MAKEOPT) patch
 $(verbose)$(%INTERP)wtouch $(PORT_FLAG)

prep_git: .symbolic
 $(verbose)$(SAY) PREP     $(PORT_NAME) $(LOG)
!ifndef PORT_REV
 $(verbose)git clone -qq $(PORT_URL) $(PORT_BASE) --recursive 
 $(verbose)if exist $(MYDIR)patches $(verbose)$(MAKE) $(MAKEOPT) patch
 $(verbose)$(%INTERP)wtouch $(PORT_FLAG)
!else
!ifeq PORT_REV
 $(verbose)git clone -qq $(PORT_URL) $(PORT_BASE) --recursive 
 $(verbose)if exist $(MYDIR)patches $(verbose)$(MAKE) $(MAKEOPT) patch
 $(verbose)$(%INTERP)wtouch $(PORT_FLAG)
!else
 $(verbose)git clone -qq $(PORT_URL) $(PORT_BASE) --recursive --branch $(PORT_REV) --single-branch
 $(verbose)if exist $(MYDIR)patches $(verbose)$(MAKE) $(MAKEOPT) patch
 $(verbose)$(%INTERP)wtouch $(PORT_FLAG)
!endif
!endif

prep_svn: .symbolic
 $(verbose)$(SAY) PREP     $(PORT_NAME) $(LOG)
#!ifeq %HOST win32
# $(verbose)$(MDHIER) $(PORT_BASE)
# $(verbose)git svn clone -qq $(PORT_URL)$(PORT_REV) $(PORT_BASE)
#   $(verbose)if exist $(MYDIR)patches $(verbose)$(MAKE) $(MAKEOPT) patch
#   $(verbose)$(%INTERP)wtouch $(PORT_FLAG)
#!else
   $(verbose)svn --non-interactive --trust-server-cert co $(PORT_URL)$(PORT_REV) $(PORT_BASE)
   $(verbose)if exist $(MYDIR)patches $(verbose)$(MAKE) $(MAKEOPT) patch
   $(verbose)$(%INTERP)wtouch $(PORT_FLAG)
#!endif
 

!endif
