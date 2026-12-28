#
# A Makefile for pmwin.dll
# (c) osFree project,
# author, date
#

DIRS = test_win_stdctl test_win_atom

PROJECT     = pmwin
DESC     = PM Windowing API
TARGET_CLASS = LIBRARY
SOURCES = stub
#ADD_COPT = -i=..$(SEP)include
#ADD_LINKOPT  = lib os2386.lib lib clib3r.lib segment type DATA shared
#DLL     = 1
DLLOPT  = initinstance terminstance
#ADD_COPT = -i=..\include
#ADD_LINKOPT  = lib os2386.lib lib clib3r.lib

!ifndef TARGETBLD
SRCDIR  = $(MYDIR)
OPTIONS = manyautodata,
ip=
ep=
!else
SRCDIR  = $(MYDIR)..$(SEP)
ADD_COPT = -bt=nt
ip=_
ep=_thunk_
SOURCES += thunk
!endif

OPTIONS += caseexact

IMPORTS = $(ip)WinInitialize  PMMERGE.5201,  &
          $(ip)WinTerminate       PMMERGE.5396,  &
          $(ip)WinCreateMsgQueue  PMMERGE.5136,  &
          $(ip)WinDestroyMsgQueue PMMERGE.5154,  &
          $(ip)WinDispatchMsg     PMMERGE.5158,  &
          $(ip)WinGetMsg          PMMERGE.5192,  &
          $(ip)WinSendMsg         PMMERGE.5334,  &
          $(ip)WinRegisterClass   PMMERGE.5315,  &
          $(ip)WinCreateStdWindow PMMERGE.5139,  &
          $(ip)WinDefWindowProc   PMMERGE.5147,  &
          $(ip)WinDestroyWindow   PMMERGE.5156,  &
!ifndef TARGETBLD
          WINQUERYDESKTOPWINDOW     PMMERGE.3047,  &
          WINQUERYOBJECTWINDOW      PMMERGE.3193,  &
          WINREGISTERCLASS          PMMERGE.3058,  &
          WINQUERYCLASSNAME         PMMERGE.3178,  &
          WINQUERYCLASSINFO         PMMERGE.2065,  &
          WINCREATEWINDOW           PMMERGE.3022,  &
          WINDESTROYWINDOW          PMMERGE.3024,  &
          WINSETWINDOWPOS           PMMERGE.3072,  &
          WINSETMULTWINDOWPOS       PMMERGE.3066,  &
          WINQUERYWINDOWPOS         PMMERGE.3053,  &
          WINENABLEWINDOW           PMMERGE.3113,  &
          WINISWINDOWENABLED        PMMERGE.3154,  &
          WINSHOWWINDOW             PMMERGE.3074,  &
          WINENABLEWINDOWUPDATE     PMMERGE.3114,  &
          WINISWINDOWVISIBLE        PMMERGE.3036,  &
          WINSETWINDOWTEXT          PMMERGE.3073,  &
          WINQUERYWINDOWTEXT        PMMERGE.3216,  &
          WINQUERYWINDOWTEXTLENGTH  PMMERGE.3217,  &
          WINWINDOWFROMID           PMMERGE.3078,  &
          WINMULTWINDOWFROMIDS      PMMERGE.2066,  &
          WINISWINDOW               PMMERGE.3035,  &
          WINISCHILD                PMMERGE.3034,  &
          WINSETPARENT              PMMERGE.3067,  &
          WINSETOWNER               PMMERGE.3262,  &
          WINQUERYWINDOW            PMMERGE.3052,  &
          WINQUERYWINDOWRECT        PMMERGE.3055,  &
          WINQUERYWINDOWPROCESS     PMMERGE.3054,  &
          WINSETWINDOWUSHORT        PMMERGE.3277,  &
          WINQUERYWINDOWUSHORT      PMMERGE.3057,  &
          WINSETWINDOWULONG         PMMERGE.3276,  &
          WINQUERYWINDOWULONG       PMMERGE.3056,  &
          WINBEGINENUMWINDOWS       PMMERGE.3015,  &
          WINGETNEXTWINDOW          PMMERGE.3031,  &
          WINENDENUMWINDOWS         PMMERGE.3115,  &
          WINWINDOWFROMPOINT        PMMERGE.3308,  &
          WINMAPWINDOWPOINTS        PMMERGE.3166,  &
          WINSUBCLASSWINDOW         PMMERGE.3075,  &
          WINLOCKWINDOW             PMMERGE.2067,  &
          WINQUERYWINDOWLOCKCOUNT   PMMERGE.2068,  &
          WINREGISTERWINDOWDESTROY  PMMERGE.3225,  &
          WINOPENWINDOWDC           PMMERGE.3041,  &
          WINGETSCREENPS            PMMERGE.3139,  &
          WINGETPS                  PMMERGE.3137,  &
          WINRELEASEPS              PMMERGE.3228,  &
          WINBEGINPAINT             PMMERGE.3016,  &
          WINENDPAINT               PMMERGE.3027,  &
          WININVALIDATERECT         PMMERGE.3033,  &
          WININVALIDATEREGION       PMMERGE.3149,  &
          WINVALIDATERECT           PMMERGE.3302,  &
          WINVALIDATEREGION         PMMERGE.3303,  &
          WINQUERYUPDATERECT        PMMERGE.3210,  &
          WINQUERYUPDATEREGION      PMMERGE.3211,  &
          WINUPDATEWINDOW           PMMERGE.3301,  &
          WINEXCLUDEUPDATEREGION    PMMERGE.3122,  &
          WINLOCKWINDOWUPDATE       PMMERGE.3164,  &
          WINLOCKVISREGIONS         PMMERGE.3163,  &
          WINWINDOWFROMDC           PMMERGE.3307,  &
          WINCREATEMSGQUEUE         PMMERGE.3020,  &
          WINDESTROYMSGQUEUE        PMMERGE.3023,  &
          WINQUERYQUEUESTATUS       PMMERGE.3200,  &
          WINSENDMSG                PMMERGE.3062,  &
          WINBROADCASTMSG          PMMERGE.3017,  &
          WININSENDMSG             PMMERGE.3146,  &
          WINGETMSG                PMMERGE.3030,  &
          WINPEEKMSG               PMMERGE.3042,  &
          WINWAITMSG               PMMERGE.3305,  &
          WINDISPATCHMSG           PMMERGE.3025,  &
          WINPOSTMSG               PMMERGE.3043,  &
          WINPOSTQUEUEMSG          PMMERGE.3173,  &
          WINQUERYMSGPOS           PMMERGE.3191,  &
          WINQUERYMSGTIME          PMMERGE.3192,  &
          WINCALLMSGFILTER         PMMERGE.3084,  &
          WINSETMSGINTEREST        PMMERGE.3260,  &
          WINSETCAPTURE            PMMERGE.3245,  &
          WINQUERYCAPTURE          PMMERGE.3176,  &
          WINSETFOCUS              PMMERGE.3065,  &
          WINQUERYFOCUS            PMMERGE.3048,  &
          WINSETACTIVEWINDOW       PMMERGE.3063,  &
          WINQUERYACTIVEWINDOW     PMMERGE.3045,  &
          WINSETSYSMODALWINDOW     PMMERGE.3069,  &
          WINQUERYSYSMODALWINDOW   PMMERGE.3050,  &
          WINISTHREADACTIVE        PMMERGE.3153,  &
          WINSTARTTIMER            PMMERGE.3282,  &
          WINSTOPTIMER             PMMERGE.3284,  &
          WINGETCURRENTTIME        PMMERGE.3129,  &
          WINLOADPOINTER           PMMERGE.2069,  &
          WINCREATEPOINTER         PMMERGE.2070,  &
          WINDESTROYPOINTER        PMMERGE.2071,  &
          OLDWINQUERYPOINTERINFO   PMMERGE.2072,  &
          WINQUERYSYSPOINTER       PMMERGE.2073,  &
          WINSETPOINTER            PMMERGE.3263,  &
          WINQUERYPOINTER          PMMERGE.3194,  &
          WINSHOWPOINTER           PMMERGE.3279,  &
          WINSETPOINTERPOS         PMMERGE.3265,  &
          WINQUERYPOINTERPOS       PMMERGE.3195,  &
          WINGETSYSBITMAP          PMMERGE.2074,  &
          WINCREATECURSOR          PMMERGE.3091,  &
          WINDESTROYCURSOR         PMMERGE.3104,  &
          WINSHOWCURSOR            PMMERGE.3278,  &
          WINQUERYCURSORINFO       PMMERGE.2075,  &
          WINLOADACCELTABLE        PMMERGE.2076,  &
          WINCREATEACCELTABLE      PMMERGE.2077,  &
          WINDESTROYACCELTABLE     PMMERGE.2078,  &
          WINTRANSLATEACCEL        PMMERGE.3298,  &
          WINSETACCELTABLE         PMMERGE.3241,  &
          WINQUERYACCELTABLE       PMMERGE.3174,  &
          WINCOPYACCELTABLE        PMMERGE.2079,  &
          WINSETHOOK               PMMERGE.3257,  &
          WINRELEASEHOOK           PMMERGE.3227,  &
          WINOPENCLIPBRD           PMMERGE.3170,  &
          WINCLOSECLIPBRD          PMMERGE.3089,  &
          WINEMPTYCLIPBRD          PMMERGE.3111,  &
          WINSETCLIPBRDOWNER       PMMERGE.3249,  &
          WINQUERYCLIPBRDOWNER     PMMERGE.3181,  &
          WINSETCLIPBRDDATA        PMMERGE.2080,  &
          WINQUERYCLIPBRDDATA      PMMERGE.3180,  &
          WINENUMCLIPBRDFMTS       PMMERGE.3119,  &
          WINQUERYCLIPBRDFMTINFO   PMMERGE.2081,  &
          WINSETCLIPBRDVIEWER      PMMERGE.3250,  &
          WINQUERYCLIPBRDVIEWER    PMMERGE.3182,  &
          WINLOADDLG               PMMERGE.3037,  &
          WINCREATEDLG             PMMERGE.3092,  &
          WINPROCESSDLG            PMMERGE.3044,  &
          WINDLGBOX                PMMERGE.3107,  &
          WINDISMISSDLG            PMMERGE.3106,  &
          WINSENDDLGITEMMSG        PMMERGE.3061,  &
          WINSETDLGITEMSHORT       PMMERGE.3252,  &
          WINQUERYDLGITEMSHORT     PMMERGE.3185,  &
          WINMAPDLGPOINTS          PMMERGE.3165,  &
          WINSUBSTITUTESTRINGS     PMMERGE.3287,  &
          WINENUMDLGITEM           PMMERGE.3120,  &
          WINSETDLGITEMTEXT        PMMERGE.3064,  &
          WINQUERYDLGITEMTEXT      PMMERGE.3186,  &
          WINLOADMENU              PMMERGE.3159,  &
          WINCREATEMENU            PMMERGE.3095,  &
          WINALARM                 PMMERGE.3014,  &
          WINMESSAGEBOX            PMMERGE.3039,  &
          WINCREATESTDWINDOW       PMMERGE.3021,  &
          WINCREATEFRAMECONTROLS   PMMERGE.3093,  &
          WINFORMATFRAME           PMMERGE.3127,  &
          WINCALCFRAMERECT         PMMERGE.3082,  &
          WINFLASHWINDOW           PMMERGE.3124,  &
          WINGETMINPOSITION        PMMERGE.3135,  &
          WINGETMAXPOSITION        PMMERGE.3134,  &
          WINQUERYSYSVALUE         PMMERGE.3051,  &
          WINSETSYSVALUE           PMMERGE.3070,  &
          WINSETSYSCOLORS          PMMERGE.3270,  &
          WINQUERYSYSCOLOR         PMMERGE.3207,  &
          WINSCROLLWINDOW          PMMERGE.3235,  &
          WINTRACKRECT             PMMERGE.3077,  &
          WINSHOWTRACKRECT         PMMERGE.3280,  &
          GPILOADBITMAP            PMMERGE.2082,  &
          WINLOADSTRING            PMMERGE.2083,  &
          WINLOADMESSAGE           PMMERGE.2084,  &
          WINSETRECTEMPTY          PMMERGE.2085,  &
          WINSETRECT               PMMERGE.2086,  &
          WINCOPYRECT              PMMERGE.2087,  &
          WINISRECTEMPTY           PMMERGE.2088,  &
          WINEQUALRECT             PMMERGE.3121,  &
          WINPTINRECT              PMMERGE.2089,  &
          WINOFFSETRECT            PMMERGE.2090,  &
          WININFLATERECT           PMMERGE.2091,  &
          WININTERSECTRECT         PMMERGE.3148,  &
          WINUNIONRECT             PMMERGE.3300,  &
          WINSUBTRACTRECT          PMMERGE.3288,  &
          WINMAKERECT              PMMERGE.2092,  &
          WINMAKEPOINTS            PMMERGE.2093,  &
          WININVERTRECT            PMMERGE.3150,  &
          WINFILLRECT              PMMERGE.3028,  &
          KBDPACKET                PMMERGE.6000,  &
          WINDRAWPOINTER           PMMERGE.3110,  &
          WINDEFWINDOWPROC         PMMERGE.2094,  &
          WINDEFDLGPROC            PMMERGE.2095,  &
          WINSYNCSTARTPGM          PMMERGE.3293,  &
          WINSCREENSWITCH          PMMERGE.3060,  &
          WINRESETSYSTEM           PMMERGE.3059,  &
          WINQUERYHUNGPROCESS      PMMERGE.2096,  &
          WINLOADSTRINGTABLE       PMMERGE.2097,  &
          WINLOADVKEYGLYPHXLATETBL PMMERGE.2098,  &
          WINLOADCHARXLATETBL      PMMERGE.2099,  &
          WINSETVKEYGLYPHXLATETBL  PMMERGE.2100,  &
          WINSETCHARXLATETBL       PMMERGE.3246,  &
          WINQUERYVKEYGLYPHXLATETBL PMMERGE.2101,  &
          WINQUERYCHARXLATETBL     PMMERGE.3177,  &
          WINVKEYGLYPHCHARXLATE    PMMERGE.3304,  &
          WINVKEYTOSCANID          PMMERGE.2102,  &
          WINQUERYPROCESSCP        PMMERGE.2103,  &
          WINGETKEYSTATE           PMMERGE.2104,  &
          WINGETPHYSKEYSTATE       PMMERGE.3136,  &
          WINSETKEYBOARDSTATETABLE PMMERGE.3258,  &
          WINENABLEPHYSINPUT       PMMERGE.3112,  &
          WINSETCP                 PMMERGE.2105,  &
          WINQUERYCP               PMMERGE.2106,  &
          WINQUERYCPLIST           PMMERGE.2107,  &
          WINCPTRANSLATESTRING     PMMERGE.2108,  &
          WINCPTRANSLATECHAR       PMMERGE.2109,  &
          WINCOMPARESTRINGS        PMMERGE.2110,  &
          WINUPPER                 PMMERGE.2111,  &
          WINUPPERCHAR             PMMERGE.2112,  &
          WINNEXTCHAR              PMMERGE.2113,  &
          WINPREVCHAR              PMMERGE.2114,  &
          WINCREATEHEAP            PMMERGE.2115,  &
          WINDESTROYHEAP           PMMERGE.2116,  &
          WINAVAILMEM              PMMERGE.2117,  &
          WINALLOCMEM              PMMERGE.2118,  &
          WINREALLOCMEM            PMMERGE.2119,  &
          WINFREEMEM               PMMERGE.2120,  &
          WINLOCKHEAP              PMMERGE.2121,  &
          WINCREATEATOMTABLE       PMMERGE.2122,  &
          WINDESTROYATOMTABLE      PMMERGE.2123,  &
          WINADDATOM               PMMERGE.2124,  &
          WINFINDATOM              PMMERGE.2125,  &
          WINDELETEATOM            PMMERGE.2126,  &
          WINQUERYATOMUSAGE        PMMERGE.2127,  &
          WINQUERYATOMLENGTH       PMMERGE.2128,  &
          WINQUERYATOMNAME         PMMERGE.2129,  &
          WINQUERYSYSTEMATOMTABLE  PMMERGE.2130,  &
          WINSETLASTERROR          PMMERGE.2131,  &
          WINGETLASTERROR          PMMERGE.2132,  &
          WINGETERRORINFO          PMMERGE.2133,  &
          WINFREEERRORINFO         PMMERGE.2134,  &
          WININITIALIZE            PMMERGE.2135,  &
          WINTERMINATE             PMMERGE.2136,  &
          WINCATCH                 PMMERGE.2137,  &
          WINTHROW                 PMMERGE.2138,  &
          WINQUERYVERSION          PMMERGE.2139,  &
          FSRSEMENTER              PMMERGE.4011,  &
          FSRSEMLEAVE              PMMERGE.4013,  &
          FSRSEMEXIT               PMMERGE.2140,  &
          FSRSEMCHECK              PMMERGE.2141,  &
          FSRSEMENTERP             PMMERGE.4012,  &
          AABGETREG                PMMERGE.2142,  &
          AABSETREG                PMMERGE.2143,  &
          VALIDATESELECTOR         PMMERGE.2144,  &
          LOADMODULEHANDLE         PMMERGE.2145,  &
          GETSCREENSELECTOR        PMMERGE.2146,  &
          IDENTIFYCODESELECTOR     PMMERGE.2147,  &
          WINQUERYWINDOWSGID       PMMERGE.3215,  &
          _WINSETERRORINFO         PMMERGE.2148,  &
          WINISPHYSINPUTENABLED    PMMERGE.3151,  &
          WINQUERYWINDOWDC         PMMERGE.3212,  &
          WINDRAWBORDER            PMMERGE.3109,  &
          WINDRAWTEXT              PMMERGE.3026,  &
          WINDRAWBITMAP            PMMERGE.3108,  &
          WINQUERYWINDOWPTR        PMMERGE.3214,  &
          WINSETWINDOWPTR          PMMERGE.3274,  &
          WIN16INITIALIZESYSTEM    PMMERGE.3032,  &
          WINTERMINATESYSTEM       PMMERGE.2149,  &
          WIN16LOCKSTARTINPUT      PMMERGE.3038,  &
          WINMSGSEMWAIT            PMMERGE.3040,  &
          WINMSGMUXSEMWAIT         PMMERGE.3168,  &
          WINSYSTEMSHUTDOWN        PMMERGE.3294,  &
          WINCANCELSHUTDOWN        PMMERGE.3019,  &
          WINSETWINDOWBITS         PMMERGE.3071,  &
          WINGETCLIPPS             PMMERGE.3128,  &
          WINSENDQUEUEMSG          PMMERGE.3240,  &
          WINSETQUEUEPROC          PMMERGE.2183,  &
          WINDEFQUEUEPROC          PMMERGE.2150,  &
          WINSAVEWINDOWPOS         PMMERGE.3234,  &
          WINFOCUSCHANGE           PMMERGE.3125,  &
          WINQUERYQUEUEINFO        PMMERGE.3049,  &
          WINCALLHELPHOOK          PMMERGE.3083,  &
          WINSETATOMTABLEOWNER     PMMERGE.3244,  &
          WINISSHUTTINGDOWN        PMMERGE.3152,  &
          WINTERMINATESHUTDOWN     PMMERGE.3076,  &
          WINSETCLASSMSGINTEREST   PMMERGE.3247,  &
          VISREGIONCALLBACK        PMMERGE.2151,  &
          WINQUERYDLGITEMTEXTLENGTH PMMERGE.3187,  &
          WINQUERYKBDLAYOUT        PMMERGE.2152,  &
          WINSETKBDLAYOUT          PMMERGE.2153,  &
          WINDDEINITIATE           PMMERGE.3097,  &
          WINDDERESPOND            PMMERGE.3099,  &
          WINDDEPOSTMSG            PMMERGE.3098,  &
          WIN16CANCELMODE          PMMERGE.3018,  &
          WINSETPRESPARAM          PMMERGE.3068,  &
          WINQUERYPRESPARAM        PMMERGE.3196,  &
          WINREMOVEPRESPARAM       PMMERGE.3230,  &
          WINTHREADASSOCQUEUE      PMMERGE.3296,  &
          WINQUEUEFROMID           PMMERGE.3220,  &
          WINQUERYSENDMSG          PMMERGE.3201,  &
          WINREPLYMSG              PMMERGE.3233,  &
          WINWAKETHREAD            PMMERGE.3306,  &
          WINLOCKINPUT             PMMERGE.3161,  &
          WINBUILDPTRHANDLE        PMMERGE.2154,  &
          DUMWINCREATEHELPINSTANCE     PMMERGE.2155,  &
          DUMWINDESTROYHELPINSTANCE    PMMERGE.2156,  &
          DUMWINASSOCIATEHELPINSTANCE  PMMERGE.2157,  &
          DUMWINCREATEHELPTABLE        PMMERGE.2158,  &
          DUMWINLOADHELPTABLE          PMMERGE.2159,  &
          DUMWINQUERYHELPINSTANCE      PMMERGE.2160,  &
          WINQUERYWINDOWMODEL          PMMERGE.3213,  &
          WINSETDESKTOPBKGND           PMMERGE.3251,  &
          WINQUERYDESKTOPBKGND         PMMERGE.3184,  &
          WINPOPUPMENU                 PMMERGE.3172,  &
          WINREALIZEPALETTE            PMMERGE.3221,  &
          DUMMYHELPENTRY               PMMERGE.2161,  &
          GETPMDDCODESELECTOR          PMMERGE.2162,  &
          WINSEMENTER                  PMMERGE.3237,  &
          WINSEMLEAVE                  PMMERGE.3238,  &
          WINQUERYPWND                 PMMERGE.2163,  &
          WINQUERYSTATE                PMMERGE.3203,  &
          WINLOADANIPOINTER            PMMERGE.3157,  &
          WINDESTROYANIPOINTER         PMMERGE.3103,  &
          WINSETANIPOINTER             PMMERGE.3243,  &
          WINENUMVKEYSCANIDS           PMMERGE.2164,  &
          WINSEMQUERY                  PMMERGE.3239,  &
          WINLOADTRANSLATIONTABLE      PMMERGE.2165,  &
          WINSETKBDLAYOUT2             PMMERGE.2166,  &
          WINSEAMLESSBOX               PMMERGE.3236,  &
          WINJIGGLEMOUSE               PMMERGE.3156,  &
          WINTRACKSEAMLESS             PMMERGE.3297,  &
          WINREGISTERSEAMLESSPROC      PMMERGE.3222,  &
          ABNORMALPROCESSEXIT          PMMERGE.5002,  &
          WINPROFCONTROL               PMMERGE.5422,  &
          DEBUGINPUTENABLE             PMMERGE.2167,  &
          DEBUGINPUT                   PMMERGE.2168,  &
          DEBUGOUTPUT                  PMMERGE.2169,  &
          DEBUGCURPOS                  PMMERGE.2170,  &
          DEBUGCLS                     PMMERGE.2171,  &
          WINDEBUGBREAK                PMMERGE.3100,  &
          DEBUGREDIRECT                PMMERGE.2172,  &
          INPUTGETDEVICEINFO           PMMERGE.3002,  &
          STARTTIMER                   PMMERGE.5107,  &
          DESTROYTIMERS                PMMERGE.5007,  &
          WINDELETELIBRARY             PMMERGE.3101,  &
          WINLOADPROCEDURE             PMMERGE.3160,  &
          WINDELETEPROCEDURE           PMMERGE.3102,  &
          WINSETMSGMODE                PMMERGE.3261,  &
          WINSETSYNCHROMODE            PMMERGE.3268,  &
          WINGETDLGMSG                 PMMERGE.3130,  &
          WINREGISTERUSERMSG           PMMERGE.3224,  &
          WINQUERYANCHORBLOCK          PMMERGE.3046,  &
          WINLANGSUPWINDOWPROC         PMMERGE.2173,  &
          WINLANGSUPDLGPROC            PMMERGE.2174,  &
          WINREGISTERUSERDATATYPE      PMMERGE.3223,  &
          FARCALLHOOK                  PMMERGE.5045,  &
          WINISWINDOWSHOWING           PMMERGE.3155,  &
          WINLOADLIBRARY               PMMERGE.3158,  &
          WINCREATEPOINTERINDIRECT     PMMERGE.2175,  &
          WINQUERYPOINTERINFO          PMMERGE.2176,  &
          WINSETMENUDATA               PMMERGE.3259,  &
          WINQUERYMENUDATA             PMMERGE.3190,  &
          WINMENUINDEXFROMID           PMMERGE.3167,  &
          WINFORCEMENUREDRAW           PMMERGE.3126,  &
          WINGETSCANSTATE              PMMERGE.3138,  &
          WINSETSCANSTATETABLE         PMMERGE.3266,  &
          WINGETERASEPS                PMMERGE.3131,  &
          WINRELEASEERASEPS            PMMERGE.3226,  &
          WINSETWINDOWDC               PMMERGE.3273,  &
          WINTRANSLATECHAR             PMMERGE.3299,  &
          WINPORTHOLEUTIL              PMMERGE.2177,  &
          WINEXPLODEWINDOW             PMMERGE.3123,  &
          WINSETACCELTABLEVALUE        PMMERGE.3242,  &
          WINQUERYACCELTABLEVALUE      PMMERGE.3175,  &
          WINSTRETCHPOINTER            PMMERGE.3286,  &
          WINSETPOINTEROWNER           PMMERGE.3264,  &
          WINGETFRAMETREEPPSIZE        PMMERGE.3133,  &
          WINGETFRAMETREEPPS           PMMERGE.3132,  &
          WINSETFRAMETREEPPS           PMMERGE.3256,  &
          WIN16GETMINWINDOWVIEWER      PMMERGE.3029,  &
          WINQUERYWORKPLACEWINDOW      PMMERGE.3219,  &
          WINLOCKPOINTERUPDATE         PMMERGE.3162,  &
          WINCHECKINPUT                PMMERGE.3088,  &
          FARFLUSHBUFHOOK              PMMERGE.3000,  &
!endif
          $(ip)WinAddAtom                   PMMERGE.5111,  &
          $(ip)WinAlarm                     PMMERGE.5113,  &
          $(ip)WinBeginEnumWindows          PMMERGE.5114,  &
          $(ip)WinBeginPaint                PMMERGE.5115,  &
          $(ip)WinCalcFrameRect             PMMERGE.5118,  &
          $(ip)WinCancelShutdown            PMMERGE.5121,  &
          $(ip)WinCloseClipbrd              PMMERGE.5124,  &
          $(ip)WinCompareStrings            PMMERGE.5125,  &
          $(ip)WinCopyAccelTable            PMMERGE.5126,  &
          $(ip)WinCopyRect                  PMMERGE.5127,  &
          $(ip)WinCpTranslateChar           PMMERGE.5128,  &
          $(ip)WinCpTranslateString         PMMERGE.5129,  &
          $(ip)WinCreateAccelTable          PMMERGE.5130,  &
          $(ip)WinCreateAtomTable           PMMERGE.5131,  &
          $(ip)WinCreateCursor              PMMERGE.5132,  &
          $(ip)WinCreatePointer             PMMERGE.5137,  &
          $(ip)WinDdeInitiate               PMMERGE.5142,  &
          $(ip)WinDdePostMsg                PMMERGE.5143,  &
          $(ip)WinDdeRespond                PMMERGE.5144,  &
          $(ip)WinDeleteAtom                PMMERGE.5148,  &
          $(ip)WinDeleteLibrary             PMMERGE.5149,  &
          $(ip)WinDestroyAccelTable         PMMERGE.5151,  &
          $(ip)WinDestroyAtomTable          PMMERGE.5152,  &
          $(ip)WinDestroyCursor             PMMERGE.5153,  &
          $(ip)WinDestroyPointer            PMMERGE.5155,  &
          $(ip)WinDismissDlg                PMMERGE.5157,  &
          $(ip)WinDrawBitmap                PMMERGE.5160,  &
          $(ip)WinDrawBorder                PMMERGE.5161,  &
          $(ip)WinDrawPointer               PMMERGE.5162,  &
          $(ip)WinEmptyClipbrd              PMMERGE.5164,  &
          $(ip)WinEnablePhysInput           PMMERGE.5165,  &
          $(ip)WinEnableWindow              PMMERGE.5166,  &
          $(ip)WinEnableWindowUpdate        PMMERGE.5167,  &
          $(ip)WinEndEnumWindows            PMMERGE.5168,  &
          $(ip)WinEndPaint                  PMMERGE.5169,  &
          $(ip)WinEnumClipbrdFmts           PMMERGE.5171,  &
          $(ip)WinEnumDlgItem               PMMERGE.5172,  &
          $(ip)WinEqualRect                 PMMERGE.5173,  &
          $(ip)WinExcludeUpdateRegion       PMMERGE.5174,  &
          $(ip)WinFillRect                  PMMERGE.5176,  &
          $(ip)WinFindAtom                  PMMERGE.5177,  &
          $(ip)WinFlashWindow               PMMERGE.5178,  &
          $(ip)WinFocusChange               PMMERGE.5179,  &
          $(ip)WinFreeErrorInfo             PMMERGE.5180,  &
          $(ip)WinGetClipPS                 PMMERGE.5181,  &
          $(ip)WinGetCurrentTime            PMMERGE.5182,  &
          $(ip)WinGetErrorInfo              PMMERGE.5185,  &
          $(ip)WinGetKeyState               PMMERGE.5188,  &
          $(ip)WinGetLastError              PMMERGE.5189,  &
          $(ip)WinGetMaxPosition            PMMERGE.5190,  &
          $(ip)WinGetMinPosition            PMMERGE.5191,  &
          $(ip)WinGetNextWindow             PMMERGE.5193,  &
          $(ip)WinGetPS                     PMMERGE.5195,  &
          $(ip)WinGetPhysKeyState           PMMERGE.5194,  &
          $(ip)WinGetScreenPS               PMMERGE.5196,  &
          $(ip)WinGetSysBitmap              PMMERGE.5197,  &
          $(ip)WinInSendMsg                 PMMERGE.5202,  &
          $(ip)WinInflateRect               PMMERGE.5200,  &
          $(ip)WinIntersectRect             PMMERGE.5203,  &
          $(ip)WinInvalidateRect            PMMERGE.5204,  &
          $(ip)WinInvalidateRegion          PMMERGE.5205,  &
          $(ip)WinInvertRect                PMMERGE.5206,  &
          $(ip)WinIsChild                   PMMERGE.5207,  &
          $(ip)WinIsPhysInputEnabled        PMMERGE.5208,  &
          $(ip)WinIsRectEmpty               PMMERGE.5209,  &
          $(ip)WinIsThreadActive            PMMERGE.5210,  &
          $(ip)WinIsWindow                  PMMERGE.5211,  &
          $(ip)WinIsWindowEnabled           PMMERGE.5212,  &
          $(ip)WinIsWindowShowing           PMMERGE.5213,  &
          $(ip)WinIsWindowVisible           PMMERGE.5214,  &
          $(ip)WinLoadAccelTable            PMMERGE.5216,  &
          $(ip)WinLoadLibrary               PMMERGE.5219,  &
          $(ip)WinLoadMenu                  PMMERGE.5220,  &
          $(ip)WinLoadMessage               PMMERGE.5221,  &
          $(ip)WinLoadPointer               PMMERGE.5222,  &
          $(ip)WinLoadString                PMMERGE.5224,  &
          $(ip)WinLockVisRegions            PMMERGE.5227,  &
          $(ip)WinLockWindowUpdate          PMMERGE.5228,  &
          $(ip)WinMakePoints                PMMERGE.5229,  &
          $(ip)WinMakeRect                  PMMERGE.5230,  &
          $(ip)WinMapDlgPoints              PMMERGE.5231,  &
          $(ip)WinMapWindowPoints           PMMERGE.5232,  &
          $(ip)WinMessageBox                PMMERGE.5233,  &
          $(ip)WinMsgSemWait                PMMERGE.5236,  &
          $(ip)WinNextChar                  PMMERGE.5238,  &
          $(ip)WinOffsetRect                PMMERGE.5239,  &
          $(ip)WinOpenClipbrd               PMMERGE.5240,  &
          $(ip)WinOpenWindowDC              PMMERGE.5241,  &
          $(ip)WinPrevChar                  PMMERGE.5246,  &
          $(ip)WinProcessDlg                PMMERGE.5247,  &
          $(ip)WinPtInRect                  PMMERGE.5248,  &
          $(ip)WinQueryAccelTable           PMMERGE.5249,  &
          $(ip)WinQueryActiveWindow         PMMERGE.5251,  &
          $(ip)WinQueryAnchorBlock          PMMERGE.5252,  &
          $(ip)WinQueryAtomLength           PMMERGE.5253,  &
          $(ip)WinQueryAtomName             PMMERGE.5254,  &
          $(ip)WinQueryAtomUsage            PMMERGE.5255,  &
          $(ip)WinQueryCapture              PMMERGE.5256,  &
          $(ip)WinQueryClassName            PMMERGE.5258,  &
          $(ip)WinQueryClipbrdData          PMMERGE.5260,  &
          $(ip)WinQueryClipbrdFmtInfo       PMMERGE.5261,  &
          $(ip)WinQueryClipbrdOwner         PMMERGE.5262,  &
          $(ip)WinQueryClipbrdViewer        PMMERGE.5263,  &
          $(ip)WinQueryCp                   PMMERGE.5264,  &
          $(ip)WinQueryCpList               PMMERGE.5265,  &
          $(ip)WinQueryCursorInfo           PMMERGE.5266,  &
          $(ip)WinQueryDesktopWindow        PMMERGE.5268,  &
          $(ip)WinQueryDlgItemShort         PMMERGE.5269,  &
          $(ip)WinQueryDlgItemText          PMMERGE.5270,  &
          $(ip)WinQueryDlgItemTextLength    PMMERGE.5271,  &
          $(ip)WinQueryFocus                PMMERGE.5272,  &
          $(ip)WinQueryMsgPos               PMMERGE.5273,  &
          $(ip)WinQueryMsgTime              PMMERGE.5274,  &
          $(ip)WinQueryObjectWindow         PMMERGE.5275,  &
          $(ip)WinQueryPointer              PMMERGE.5277,  &
          $(ip)WinQueryPointerInfo          PMMERGE.5278,  &
          $(ip)WinQueryPointerPos           PMMERGE.5279,  &
          $(ip)WinQueryQueueInfo            PMMERGE.5282,  &
          $(ip)WinQueryQueueStatus          PMMERGE.5283,  &
          $(ip)WinQuerySysColor             PMMERGE.5289,  &
          $(ip)WinQuerySysModalWindow       PMMERGE.5290,  &
          $(ip)WinQuerySysPointer           PMMERGE.5291,  &
          $(ip)WinQuerySysValue             PMMERGE.5294,  &
          $(ip)WinQuerySystemAtomTable      PMMERGE.5293,  &
          $(ip)WinQueryUpdateRect           PMMERGE.5297,  &
          $(ip)WinQueryUpdateRegion         PMMERGE.5298,  &
          $(ip)WinQueryVersion              PMMERGE.5299,  &
          $(ip)WinQueryWindow               PMMERGE.5301,  &
          $(ip)WinQueryWindowDC             PMMERGE.5302,  &
          $(ip)WinQueryWindowPos            PMMERGE.5304,  &
          $(ip)WinQueryWindowProcess        PMMERGE.5305,  &
          $(ip)WinQueryWindowPtr            PMMERGE.5306,  &
          $(ip)WinQueryWindowRect           PMMERGE.5307,  &
          $(ip)WinQueryWindowText           PMMERGE.5308,  &
          $(ip)WinQueryWindowTextLength     PMMERGE.5309,  &
          $(ip)WinQueryWindowULong          PMMERGE.5311,  &
          $(ip)WinQueryWindowUShort         PMMERGE.5312,  &
          $(ip)WinRegisterUserDatatype      PMMERGE.5318,  &
          $(ip)WinRegisterUserMsg           PMMERGE.5319,  &
          $(ip)WinReleasePS                 PMMERGE.5322,  &
          $(ip)WinScrollWindow              PMMERGE.5328,  &
          $(ip)WinSetAccelTable             PMMERGE.5335,  &
          $(ip)WinSetActiveWindow           PMMERGE.5337,  &
          $(ip)WinSetCapture                PMMERGE.5338,  &
          $(ip)WinSetClassMsgInterest       PMMERGE.5340,  &
          $(ip)WinSetClipbrdData            PMMERGE.5342,  &
          $(ip)WinSetClipbrdOwner           PMMERGE.5343,  &
          $(ip)WinSetClipbrdViewer          PMMERGE.5344,  &
          $(ip)WinSetCp                     PMMERGE.5345,  &
          $(ip)WinSetDlgItemShort           PMMERGE.5347,  &
          $(ip)WinSetDlgItemText            PMMERGE.5348,  &
          $(ip)WinSetFocus                  PMMERGE.5350,  &
          $(ip)WinSetMsgInterest            PMMERGE.5354,  &
          $(ip)WinSetMsgMode                PMMERGE.5355,  &
          $(ip)WinSetMultWindowPos          PMMERGE.5356,  &
          $(ip)WinSetOwner                  PMMERGE.5357,  &
          $(ip)WinSetParent                 PMMERGE.5359,  &
          $(ip)WinSetPointer                PMMERGE.5360,  &
          $(ip)WinSetPointerPos             PMMERGE.5362,  &
          $(ip)WinSetRect                   PMMERGE.5364,  &
          $(ip)WinSetRectEmpty              PMMERGE.5365,  &
          $(ip)WinSetSynchroMode            PMMERGE.5366,  &
          $(ip)WinSetSysColors              PMMERGE.5368,  &
          $(ip)WinSetSysModalWindow         PMMERGE.5370,  &
          $(ip)WinSetSysValue               PMMERGE.5372,  &
          $(ip)WinSetWindowBits             PMMERGE.5374,  &
          $(ip)WinSetWindowPos              PMMERGE.5375,  &
          $(ip)WinSetWindowPtr              PMMERGE.5376,  &
          $(ip)WinSetWindowText             PMMERGE.5377,  &
          $(ip)WinSetWindowULong            PMMERGE.5379,  &
          $(ip)WinSetWindowUShort           PMMERGE.5380,  &
          $(ip)WinShowCursor                PMMERGE.5381,  &
          $(ip)WinShowPointer               PMMERGE.5382,  &
          $(ip)WinShowTrackRect             PMMERGE.5383,  &
          $(ip)WinShowWindow                PMMERGE.5384,  &
          $(ip)WinStartTimer                PMMERGE.5386,  &
          $(ip)WinStopTimer                 PMMERGE.5387,  &
          $(ip)WinSubstituteStrings         PMMERGE.5390,  &
          $(ip)WinSubtractRect              PMMERGE.5391,  &
          $(ip)WinTrackRect                 PMMERGE.5399,  &
          $(ip)WinUnionRect                 PMMERGE.5402,  &
          $(ip)WinUpdateWindow              PMMERGE.5403,  &
          $(ip)WinUpper                     PMMERGE.5404,  &
          $(ip)WinUpperChar                 PMMERGE.5405,  &
          $(ip)WinValidateRect              PMMERGE.5406,  &
          $(ip)WinValidateRegion            PMMERGE.5407,  &
          $(ip)WinWaitMsg                   PMMERGE.5410,  &
          $(ip)WinWindowFromDC              PMMERGE.5413,  &
          $(ip)WinWindowFromID              PMMERGE.5414,  &
          $(ip)WinWindowFromPoint           PMMERGE.5415,  &
          $(ip)WinBroadcastMsg              PMMERGE.5116,  &
          $(ip)WinPostQueueMsg              PMMERGE.5245,  &
          $(ip)WinSendDlgItemMsg            PMMERGE.5333,  &
          $(ip)WinTranslateAccel            PMMERGE.5401,  &
          $(ip)WinCallMsgFilter             PMMERGE.5120,  &
          $(ip)WinCreateFrameControls       PMMERGE.5134,  &
          $(ip)WinCreateMenu                PMMERGE.5135,  &
          $(ip)WinCreateWindow              PMMERGE.5141,  &
          $(ip)WinDefDlgProc                PMMERGE.5146,  &
          $(ip)WinDrawText                  PMMERGE.5163,  &
          $(ip)WinGetDlgMsg                 PMMERGE.5183,  &
          $(ip)WinMsgMuxSemWait             PMMERGE.5235,  &
          $(ip)WinMultWindowFromIDs         PMMERGE.5237,  &
          $(ip)WinPeekMsg                   PMMERGE.5242,  &
          $(ip)WinPostMsg                   PMMERGE.5244,  &
          $(ip)WinSetKeyboardStateTable     PMMERGE.5353,  &
          $(ip)WinCreateDlg                 PMMERGE.5133,  &
          $(ip)WinDlgBox                    PMMERGE.5159,  &
          $(ip)WinLoadDlg                   PMMERGE.5218,  &
          $(ip)WinQueryClassInfo            PMMERGE.5257,  &
          $(ip)WinReleaseHook               PMMERGE.5321,  &
          $(ip)WinSetHook                   PMMERGE.5352,  &
          $(ip)WinSubclassWindow            PMMERGE.5389,  &
          $(ip)WinSetClassThunkProc         PMMERGE.5341,  &
          $(ip)WinQueryClassThunkProc       PMMERGE.5259,  &
          $(ip)WinSetWindowThunkProc        PMMERGE.5378,  &
          $(ip)WinQueryWindowThunkProc      PMMERGE.5310,  &
          $(ip)WinQueryWindowModel          PMMERGE.5303,  &
          $(ip)WinSetDesktopBkgnd           PMMERGE.5346,  &
          $(ip)WinQueryDesktopBkgnd         PMMERGE.5267,  &
          $(ip)WinPopupMenu                 PMMERGE.5243,  &
          $(ip)WinSetPresParam              PMMERGE.5363,  &
          $(ip)WinQueryPresParam            PMMERGE.5280,  &
          $(ip)WinRemovePresParam           PMMERGE.5323,  &
          $(ip)WinRealizePalette            PMMERGE.5314,  &
          $(ip)WinCreatePointerIndirect     PMMERGE.5138,  &
          $(ip)WinSaveWindowPos             PMMERGE.5327,  &
          $(ip)WINCREATEFARHEAP             PMMERGE.2178,  &
          $(ip)WINDESTROYFARHEAP            PMMERGE.2179,  &
          $(ip)WINALLOCFARMEM               PMMERGE.2180,  &
          $(ip)WINFREEFARMEM                PMMERGE.2181,  &
          $(ip)WINREALLOCFARMEM             PMMERGE.2182,  &
          $(ip)WinGetErasePS                PMMERGE.5184,  &
          $(ip)WinReleaseErasePS            PMMERGE.5320,  &
          $(ip)DEBUG32INPUT                 PMMERGE.5005,  &
          $(ip)DEBUG32OUTPUT                PMMERGE.5006,  &
          $(ip)DEBUG32CURPOS                PMMERGE.5004,  &
          $(ip)DEBUG32CLS                   PMMERGE.5003,  &
          $(ip)Win32DebugBreak              PMMERGE.5145,  &
          $(ip)WINSETCLASSTHUNKPROC         PMMERGE.3248,  &
          $(ip)WINQUERYCLASSTHUNKPROC       PMMERGE.3179,  &
          $(ip)WINSETWINDOWTHUNKPROC        PMMERGE.3275,  &
          $(ip)WINQUERYWINDOWTHUNKPROC      PMMERGE.3218,  &
          $(ip)WinSystemShutdown            PMMERGE.5395,  &
          $(ip)WinBuildPtrHandle            PMMERGE.5117,  &
          $(ip)WinExplodeWindow             PMMERGE.5175,  &
          $(ip)WinSetAccelTableValue        PMMERGE.5336,  &
          $(ip)WinQueryAccelTableValue      PMMERGE.5250,  &
          $(ip)WinStretchPointer            PMMERGE.5388,  &
          $(ip)AAB32GETREG                  PMMERGE.5000,  &
          $(ip)AAB32SETREG                  PMMERGE.5001,  &
          $(ip)WinSetPointerOwner           PMMERGE.5361,  &
          $(ip)WinGetFrameTreePPSize        PMMERGE.5187,  &
          $(ip)WinGetFrameTreePPs           PMMERGE.5186,  &
          $(ip)WinSetFrameTreePPs           PMMERGE.5351,  &
          $(ip)WinQueryProcessCP            PMMERGE.5281,  &
          $(ip)WinVisRegionNotify           PMMERGE.5408,  &
          $(ip)WinSetErrorInfo              PMMERGE.5349,  &
          $(ip)WinWaitEventSem              PMMERGE.5409,  &
          $(ip)WinRequestMutexSem           PMMERGE.5326,  &
          $(ip)WinWaitMuxWaitSem            PMMERGE.5411,  &
!ifndef TARGETBLD
          WINSETSYSCLIPBRDVIEWER       PMMERGE.3269,  &
!endif
          $(ip)WinSetSysClipbrdViewer       PMMERGE.5367,  &
          $(ip)WinSemQuery                  PMMERGE.5332,  &
          $(ip)WinSemEnter                  PMMERGE.5330,  &
          $(ip)WinSemLeave                  PMMERGE.5331,  &
          $(ip)WinLoadProcedure             PMMERGE.5223,  &
          $(ip)WinDeleteProcedure           PMMERGE.5150,  &
          $(ip)WinMoveCursor                PMMERGE.5234,  &
          $(ip)WinQuerySendMsg              PMMERGE.5284,  &
          $(ip)WinReplyMsg                  PMMERGE.5325,  &
          $(ip)WinWakeThread                PMMERGE.5412,  &
          $(ip)WinQueueFromID               PMMERGE.5313,  &
          $(ip)WinThreadAssocQueue          PMMERGE.5398,  &
          $(ip)WinLockInput                 PMMERGE.5225,  &
          $(ip)WinSetSysFont                PMMERGE.5369,  &
          $(ip)WinLockPointerUpdate         PMMERGE.5226,  &
          $(ip)WinCheckInput                PMMERGE.5123,  &
          $(ip)Far32LockupHook              PMMERGE.5044,  &
          $(ip)WinQueryVisibleRegion        PMMERGE.5300,  &
          $(ip)WinSetVisibleRegionNotify    PMMERGE.5373,  &
          $(ip)WinSetSysPointerData         PMMERGE.5371,  &
          $(ip)WinQuerySysPointerData       PMMERGE.5292,  &
          $(ip)WinSeamlessBox               PMMERGE.5329,  &
          $(ip)WinJiggleMouse               PMMERGE.5215,  &
          $(ip)WinTrackSeamless             PMMERGE.5400,  &
          $(ip)WinRegisterSeamlessProc      PMMERGE.5317,  &
          $(ip)WinSetCharXlateTbl           PMMERGE.5339,  &
          $(ip)WinMspInit                   PMMERGE.5420,  &
          $(ip)WinMspAlloc                  PMMERGE.5418,  &
          $(ip)WinMspFree                   PMMERGE.5419,  &
          $(ip)ThkDos16SetFgnd              PMMERGE.5109,  &
          $(ip)InputGetDeviceInfo           PMMERGE.5068,  &
          $(ip)WinRegisterPen               PMMERGE.5316,  &
          $(ip)WinMessageBox2               PMMERGE.5417,  &
          $(ip)fPenAvail                    PMMERGE.6201,  &
          $(ip)WinDrawTabbedText            PMMERGE.5432,  &
          $(ip)PMREQUESTMUTEXSEM            PMMERGE.5071,  &
          $(ip)PMRELEASEMUTEXSEM            PMMERGE.5070,  &
          $(ip)WinQueryPointerClipRect      PMMERGE.5433,  &
          $(ip)WinSetPointerClipRect        PMMERGE.5434,  &
          $(ip)WinWaitMsgTimeout            PMMERGE.5436,  &
          $(ip)WinIsWindowOfClass           PMMERGE.5437,  &
          $(ip)WinSetAtomTableOwner         PMMERGE.5438,  &
          $(ip)WinXxCreateHeap              PMMERGE.5425,  &
          $(ip)WinXxDestroyHeap             PMMERGE.5426,  &
          $(ip)WinXxAllocMem                PMMERGE.5424,  &
          $(ip)WinXxFreeMem                 PMMERGE.5427,  &
          $(ip)WinXxAllocFill               PMMERGE.5423,  &
          $(ip)WinXxReallocMem              PMMERGE.5429,  &
          $(ip)WinXxQueryMemSize            PMMERGE.5439,  &
          $(ip)WinSetClipRegion             PMMERGE.5440,  &
          $(ip)WinQueryClipRegion           PMMERGE.5441,  &
          $(ip)Win32AddClipbrdViewer        PMMERGE.5442,  &
          $(ip)Win32RemoveClipbrdViewer     PMMERGE.5443,  &
          $(ip)Win32QueryClipbrdViewerChain PMMERGE.5444,  &
          $(ip)Win32IncrementAtomUsage      PMMERGE.5445,  &
          $(ip)DaxQueryOpenClipbrdWindow    PMMERGE.5446,  &
          $(ip)WinSetDaxData                PMMERGE.5448,  &
          $(ip)WinQueryDaxData              PMMERGE.5447,  &
          $(ip)WINENUMPROPERTIES            PMMERGE.5449,  &
          $(ip)WINQUERYPROPERTY             PMMERGE.5450,  &
          $(ip)WINREMOVEPROPERTY            PMMERGE.5451,  &
          $(ip)WINSETPROPERTY               PMMERGE.5452,  &
          $(ip)WINENUMCLASSPROPERTIES       PMMERGE.5453,  &
          $(ip)WINQUERYCLASSPROPERTY        PMMERGE.5454,  &
          $(ip)WINREMOVECLASSPROPERTY       PMMERGE.5455,  &
          $(ip)WINSETCLASSPROPERTY          PMMERGE.5456,  &
          $(ip)Win32SetKbdLayout            PMMERGE.5458,  &
          $(ip)Win32GetAFCValue             PMMERGE.5461,  &
          $(ip)Win32SetAFCValue             PMMERGE.5462,  &
          $(ip)WinLoadVkeyGlyphXlatetbl     PMMERGE.5463,  &
          $(ip)WinSetVKeyGlyphXlatetbl      PMMERGE.5464,  &
          $(ip)WinQueryVKeyGlyphXlatetbl    PMMERGE.5465,  &
          $(ip)WinTrackWindow               PMMERGE.5466,  &
          $(ip)WinSemEnterTimeout           PMMERGE.5467,  &
          $(ip)WinSetDesktopWorkArea        PMMERGE.5468,  &
          $(ip)WinQueryDesktopWorkArea      PMMERGE.5469,  &
          $(ip)Win32TranslateChar2          PMMERGE.5473,  &
          $(ip)Win32WaitForIdleThread       PMMERGE.5474,  &
          $(ip)WinXXCreateHeap2             PMMERGE.5475,  &
          $(ip)WinQuerySharedHeapData       PMMERGE.5476,  &
          $(ip)Win32QueryActiveOtherWindow  PMMERGE.5477,  &
          $(ip)Win32EnumVkeyScanIDs         PMMERGE.5478,  &
          $(ip)WINSETLANGINFO               PMMERGE.3500,  &
          $(ip)WINQUERYLANGINFO             PMMERGE.3501,  &
          $(ip)WINSETKBDLAYER               PMMERGE.3502,  &
          $(ip)WINQUERYKBDLAYER             PMMERGE.3503,  &
          $(ip)WINSETLANGVIEWER             PMMERGE.3504,  &
          $(ip)WINQUERYLANGVIEWER           PMMERGE.3505,  &
          $(ip)WINPOUREVENT                 PMMERGE.3600,  &
          $(ip)WINSETMSGQIMINFO             PMMERGE.3601,  &
          $(ip)WINQUERYMSGQIMINFO           PMMERGE.3602,  &
          $(ip)DaxCreateCaret               PMMERGE.10000,  &
          $(ip)DaxDestroyCaret              PMMERGE.10001,  &
          $(ip)DaxGetCaretBlinkTime         PMMERGE.10002,  &
          $(ip)DaxHideCaret                 PMMERGE.10004,  &
          $(ip)DaxSetCaretBlinkTime         PMMERGE.10005,  &
          $(ip)DaxShowCaret                 PMMERGE.10007,  &
          $(ip)DaxShowCursor                PMMERGE.10018,  &
          $(ip)DaxSwapMouseButton           PMMERGE.10019,  &
          $(ip)LookupAtom                   PMMERGE.10020,  &
          $(ip)DaxOpenClipbrd               PMMERGE.10021

EXPORTS = $(ep)WinInitialize.763,  &
          $(ep)WinTerminate.               00888,  &
          $(ep)WinCreateMsgQueue.          00716,  &
          $(ep)WinDestroyMsgQueue.         00726,  &
          $(ep)WinDestroyWindow.           00728,  &
          $(ep)WinCreateStdWindow.         00908,  &
          $(ep)WinDefWindowProc.           00911,  &
          $(ep)WinDispatchMsg.             00912,  &
          $(ep)WinGetMsg.                  00915,  &
          $(ep)WinSendMsg.                 00920,  &
          $(ep)WinRegisterClass.           00926,  &
!ifndef TARGETBLD
          WINQUERYDESKTOPWINDOW       .00001 RESIDENT,  &
          WINQUERYOBJECTWINDOW        .00002 RESIDENT,  &
          WINREGISTERCLASS            .00003 RESIDENT,  &
          WINQUERYCLASSNAME           .00004 RESIDENT,  &
          WINQUERYCLASSINFO           .00005 RESIDENT,  &
          WINCREATEWINDOW             .00006 RESIDENT,  &
          WINDESTROYWINDOW            .00007 RESIDENT,  &
          WINSETWINDOWPOS             .00008 RESIDENT,  &
          WINSETMULTWINDOWPOS         .00009 RESIDENT,  &
          WINQUERYWINDOWPOS           .00010 RESIDENT,  &
          WINENABLEWINDOW             .00011 RESIDENT,  &
          WINISWINDOWENABLED          .00012 RESIDENT,  &
          WINSHOWWINDOW               .00013 RESIDENT,  &
          WINENABLEWINDOWUPDATE       .00014 RESIDENT,  &
          WINISWINDOWVISIBLE          .00015 RESIDENT,  &
          WINSETWINDOWTEXT            .00016 RESIDENT,  &
          WINQUERYWINDOWTEXT          .00017 RESIDENT,  &
          WINQUERYWINDOWTEXTLENGTH    .00018 RESIDENT,  &
          WINWINDOWFROMID             .00019 RESIDENT,  &
          WINMULTWINDOWFROMIDS        .00020 RESIDENT,  &
          WINISWINDOW                 .00021 RESIDENT,  &
          WINISCHILD                  .00022 RESIDENT,  &
          WINSETPARENT                .00023 RESIDENT,  &
          WINSETOWNER                 .00024 RESIDENT,  &
          WINQUERYWINDOW              .00025 RESIDENT,  &
          WINQUERYWINDOWRECT          .00026 RESIDENT,  &
          WINQUERYWINDOWPROCESS       .00027 RESIDENT,  &
          WINSETWINDOWUSHORT          .00028 RESIDENT,  &
          WINQUERYWINDOWUSHORT        .00029 RESIDENT,  &
          WINSETWINDOWULONG           .00030 RESIDENT,  &
          WINQUERYWINDOWULONG         .00031 RESIDENT,  &
          WINBEGINENUMWINDOWS         .00032 RESIDENT,  &
          WINGETNEXTWINDOW            .00033 RESIDENT,  &
          WINENDENUMWINDOWS           .00034 RESIDENT,  &
          WINWINDOWFROMPOINT          .00035 RESIDENT,  &
          WINMAPWINDOWPOINTS          .00036 RESIDENT,  &
          WINSUBCLASSWINDOW           .00037 RESIDENT,  &
          WINLOCKWINDOW               .00038 RESIDENT,  &
          WINQUERYWINDOWLOCKCOUNT     .00039 RESIDENT,  &
          WINREGISTERWINDOWDESTROY    .00040 RESIDENT,  &
          WINOPENWINDOWDC             .00041 RESIDENT,  &
          WINGETSCREENPS              .00042 RESIDENT,  &
          WINGETPS                    .00043 RESIDENT,  &
          WINRELEASEPS                .00044 RESIDENT,  &
          WINBEGINPAINT               .00045 RESIDENT,  &
          WINENDPAINT                 .00046 RESIDENT,  &
          WININVALIDATERECT           .00047 RESIDENT,  &
          WININVALIDATEREGION         .00048 RESIDENT,  &
          WINVALIDATERECT             .00049 RESIDENT,  &
          WINVALIDATEREGION           .00050 RESIDENT,  &
          WINQUERYUPDATERECT          .00051 RESIDENT,  &
          WINQUERYUPDATEREGION        .00052 RESIDENT,  &
          WINUPDATEWINDOW             .00053 RESIDENT,  &
          WINEXCLUDEUPDATEREGION      .00054 RESIDENT,  &
          WINLOCKWINDOWUPDATE         .00055 RESIDENT,  &
          WINLOCKVISREGIONS           .00056 RESIDENT,  &
          WINWINDOWFROMDC             .00057 RESIDENT,  &
          WINCREATEMSGQUEUE           .00058 RESIDENT,  &
          WINDESTROYMSGQUEUE          .00059 RESIDENT,  &
          WINQUERYQUEUESTATUS         .00060 RESIDENT,  &
          WINSENDMSG                  .00061 RESIDENT,  &
          WINBROADCASTMSG             .00063 RESIDENT,  &
          WININSENDMSG                .00064 RESIDENT,  &
          WINGETMSG                   .00065 RESIDENT,  &
          WINPEEKMSG                  .00066 RESIDENT,  &
          WINWAITMSG                  .00067 RESIDENT,  &
          WINDISPATCHMSG              .00068 RESIDENT,  &
          WINPOSTMSG                  .00069 RESIDENT,  &
          WINPOSTQUEUEMSG             .00070 RESIDENT,  &
          WINQUERYMSGPOS              .00071 RESIDENT,  &
          WINQUERYMSGTIME             .00072 RESIDENT,  &
          WINCALLMSGFILTER            .00073 RESIDENT,  &
          WINSETMSGINTEREST           .00074 RESIDENT,  &
          WINSETCAPTURE               .00075 RESIDENT,  &
          WINQUERYCAPTURE             .00076 RESIDENT,  &
          WINSETFOCUS                 .00077 RESIDENT,  &
          WINQUERYFOCUS               .00078 RESIDENT,  &
          WINSETACTIVEWINDOW          .00079 RESIDENT,  &
          WINQUERYACTIVEWINDOW        .00080 RESIDENT,  &
          WINSETSYSMODALWINDOW        .00081 RESIDENT,  &
          WINQUERYSYSMODALWINDOW      .00082 RESIDENT,  &
          WINISTHREADACTIVE           .00083 RESIDENT,  &
          WINSTARTTIMER               .00084 RESIDENT,  &
          WINSTOPTIMER                .00085 RESIDENT,  &
          WINGETCURRENTTIME           .00086 RESIDENT,  &
          WINLOADPOINTER              .00087 RESIDENT,  &
          WINCREATEPOINTER            .00088 RESIDENT,  &
          WINDESTROYPOINTER           .00089 RESIDENT,  &
          WINQUERYSYSPOINTER          .00091 RESIDENT,  &
          WINSETPOINTER               .00092 RESIDENT,  &
          WINQUERYPOINTER             .00093 RESIDENT,  &
          WINSHOWPOINTER              .00094 RESIDENT,  &
          WINSETPOINTERPOS            .00095 RESIDENT,  &
          WINQUERYPOINTERPOS          .00096 RESIDENT,  &
          WINGETSYSBITMAP             .00097 RESIDENT,  &
          WINCREATECURSOR             .00098 RESIDENT,  &
          WINDESTROYCURSOR            .00099 RESIDENT,  &
          WINSHOWCURSOR               .00100 RESIDENT,  &
          WINQUERYCURSORINFO          .00101 RESIDENT,  &
          WINLOADACCELTABLE           .00102 RESIDENT,  &
          WINCREATEACCELTABLE         .00103 RESIDENT,  &
          WINDESTROYACCELTABLE        .00104 RESIDENT,  &
          WINTRANSLATEACCEL           .00105 RESIDENT,  &
          WINSETACCELTABLE            .00106 RESIDENT,  &
          WINQUERYACCELTABLE          .00107 RESIDENT,  &
          WINCOPYACCELTABLE           .00108 RESIDENT,  &
          WINSETHOOK                  .00109 RESIDENT,  &
          WINRELEASEHOOK              .00110 RESIDENT,  &
          WINOPENCLIPBRD              .00111 RESIDENT,  &
          WINCLOSECLIPBRD             .00112 RESIDENT,  &
          WINEMPTYCLIPBRD             .00113 RESIDENT,  &
          WINSETCLIPBRDOWNER          .00114 RESIDENT,  &
          WINQUERYCLIPBRDOWNER        .00115 RESIDENT,  &
          WINSETCLIPBRDDATA           .00116 RESIDENT,  &
          WINQUERYCLIPBRDDATA         .00117 RESIDENT,  &
          WINENUMCLIPBRDFMTS          .00118 RESIDENT,  &
          WINQUERYCLIPBRDFMTINFO      .00119 RESIDENT,  &
          WINSETCLIPBRDVIEWER         .00120 RESIDENT,  &
          WINQUERYCLIPBRDVIEWER       .00121 RESIDENT,  &
          WINLOADDLG                  .00122 RESIDENT,  &
          WINCREATEDLG                .00123 RESIDENT,  &
          WINPROCESSDLG               .00124 RESIDENT,  &
          WINDLGBOX                   .00125 RESIDENT,  &
          WINDISMISSDLG               .00126 RESIDENT,  &
          WINSENDDLGITEMMSG           .00127 RESIDENT,  &
          WINSETDLGITEMSHORT          .00128 RESIDENT,  &
          WINQUERYDLGITEMSHORT        .00129 RESIDENT,  &
          WINMAPDLGPOINTS             .00130 RESIDENT,  &
          WINSUBSTITUTESTRINGS        .00132 RESIDENT,  &
          WINENUMDLGITEM              .00133 RESIDENT,  &
          WINSETDLGITEMTEXT           .00134 RESIDENT,  &
          WINQUERYDLGITEMTEXT         .00135 RESIDENT,  &
          WINLOADMENU                 .00136 RESIDENT,  &
          WINCREATEMENU               .00137 RESIDENT,  &
          WINALARM                    .00138 RESIDENT,  &
          WINMESSAGEBOX               .00139 RESIDENT,  &
          WINCREATESTDWINDOW          .00140 RESIDENT,  &
          WINCREATEFRAMECONTROLS      .00141 RESIDENT,  &
          WINCALCFRAMERECT            .00143 RESIDENT,  &
          WINFLASHWINDOW              .00144 RESIDENT,  &
          WINGETMINPOSITION           .00146 RESIDENT,  &
          WINGETMAXPOSITION           .00147 RESIDENT,  &
          WINQUERYSYSVALUE            .00149 RESIDENT,  &
          WINSETSYSVALUE              .00150 RESIDENT,  &
          WINSETSYSCOLORS             .00151 RESIDENT,  &
          WINQUERYSYSCOLOR            .00152 RESIDENT,  &
          WINSCROLLWINDOW             .00153 RESIDENT,  &
          WINTRACKRECT                .00154 RESIDENT,  &
          WINSHOWTRACKRECT            .00155 RESIDENT,  &
          GPILOADBITMAP               .00156 RESIDENT,  &
          WINLOADSTRING               .00157 RESIDENT,  &
          WINLOADMESSAGE              .00158 RESIDENT,  &
          WINSETRECTEMPTY             .00159 RESIDENT,  &
          WINSETRECT                  .00160 RESIDENT,  &
          WINCOPYRECT                 .00161 RESIDENT,  &
          WINISRECTEMPTY              .00162 RESIDENT,  &
          WINEQUALRECT                .00163 RESIDENT,  &
          WINPTINRECT                 .00164 RESIDENT,  &
          WINOFFSETRECT               .00165 RESIDENT,  &
          WININFLATERECT              .00166 RESIDENT,  &
          WININTERSECTRECT            .00167 RESIDENT,  &
          WINUNIONRECT                .00168 RESIDENT,  &
          WINSUBTRACTRECT             .00169 RESIDENT,  &
          WINMAKERECT                 .00170 RESIDENT,  &
          WINMAKEPOINTS               .00171 RESIDENT,  &
          WININVERTRECT               .00172 RESIDENT,  &
          WINFILLRECT                 .00173 RESIDENT,  &
          KBDPACKET                   .00174 RESIDENT,  &
          WINDRAWPOINTER              .00177 RESIDENT,  &
          WINDEFWINDOWPROC            .00178 RESIDENT,  &
          WINDEFDLGPROC               .00179 RESIDENT,  &
          WINGETKEYSTATE              .00211 RESIDENT,  &
          WINGETPHYSKEYSTATE          .00212 RESIDENT,  &
          WINSETKEYBOARDSTATETABLE    .00213 RESIDENT,  &
          WINENABLEPHYSINPUT          .00214 RESIDENT,  &
          WINSETCP                    .00215 RESIDENT,  &
          WINQUERYCP                  .00216 RESIDENT,  &
          WINQUERYCPLIST              .00217 RESIDENT,  &
          WINCPTRANSLATESTRING        .00218 RESIDENT,  &
          WINCPTRANSLATECHAR          .00219 RESIDENT,  &
          WINCOMPARESTRINGS           .00220 RESIDENT,  &
          WINUPPER                    .00221 RESIDENT,  &
          WINUPPERCHAR                .00222 RESIDENT,  &
          WINNEXTCHAR                 .00223 RESIDENT,  &
          WINPREVCHAR                 .00224 RESIDENT,  &
          WINCREATEHEAP               .00225 RESIDENT,  &
          WINDESTROYHEAP              .00226 RESIDENT,  &
          WINAVAILMEM                 .00227 RESIDENT,  &
          WINALLOCMEM                 .00228 RESIDENT,  &
          WINREALLOCMEM               .00229 RESIDENT,  &
          WINFREEMEM                  .00230 RESIDENT,  &
          WINLOCKHEAP                 .00231 RESIDENT,  &
          WINCREATEATOMTABLE          .00233 RESIDENT,  &
          WINDESTROYATOMTABLE         .00234 RESIDENT,  &
          WINADDATOM                  .00235 RESIDENT,  &
          WINFINDATOM                 .00236 RESIDENT,  &
          WINDELETEATOM               .00237 RESIDENT,  &
          WINQUERYATOMUSAGE           .00238 RESIDENT,  &
          WINQUERYATOMLENGTH          .00239 RESIDENT,  &
          WINQUERYATOMNAME            .00240 RESIDENT,  &
          WINQUERYSYSTEMATOMTABLE     .00241 RESIDENT,  &
          WINGETLASTERROR             .00243 RESIDENT,  &
          WINGETERRORINFO             .00244 RESIDENT,  &
          WINFREEERRORINFO            .00245 RESIDENT,  &
          WININITIALIZE               .00246 RESIDENT,  &
          WINTERMINATE                .00247 RESIDENT,  &
          WINCATCH                    .00248 RESIDENT,  &
          WINTHROW                    .00249 RESIDENT,  &
          WINQUERYVERSION             .00250 RESIDENT,  &
          WINISPHYSINPUTENABLED       .00264 RESIDENT,  &
          WINQUERYWINDOWDC            .00265 RESIDENT,  &
          WINDRAWBORDER               .00266 RESIDENT,  &
          WINDRAWTEXT                 .00267 RESIDENT,  &
          WINDRAWBITMAP               .00268 RESIDENT,  &
          WINQUERYWINDOWPTR           .00269 RESIDENT,  &
          WINSETWINDOWPTR             .00270 RESIDENT,  &
          WINMSGSEMWAIT               .00274 RESIDENT,  &
          WINMSGMUXSEMWAIT            .00275 RESIDENT,  &
          WINCANCELSHUTDOWN           .00277 RESIDENT,  &
          WINSETWINDOWBITS            .00278 RESIDENT,  &
          WINGETCLIPPS                .00279 RESIDENT,  &
          WINSAVEWINDOWPOS            .00285 RESIDENT,  &
          WINFOCUSCHANGE              .00286 RESIDENT,  &
          WINQUERYQUEUEINFO           .00287 RESIDENT,  &
          WINSETCLASSMSGINTEREST      .00292 RESIDENT,  &
          WINQUERYDLGITEMTEXTLENGTH   .00294 RESIDENT,  &
          WINDDEINITIATE              .00297 RESIDENT,  &
          WINDDERESPOND               .00298 RESIDENT,  &
          WINDDEPOSTMSG               .00299 RESIDENT,  &
          WINSETPRESPARAM             .00301 RESIDENT,  &
          WINQUERYPRESPARAM           .00302 RESIDENT,  &
          WINREMOVEPRESPARAM          .00303 RESIDENT,  &
          WINBUILDPTRHANDLE           .00310 RESIDENT,  &
          WINQUERYWINDOWMODEL         .00317 RESIDENT,  &
          WINSETDESKTOPBKGND          .00318 RESIDENT,  &
          WINQUERYDESKTOPBKGND        .00319 RESIDENT,  &
          WINPOPUPMENU                .00320 RESIDENT,  &
          WINREALIZEPALETTE           .00321 RESIDENT,  &
          WINDELETELIBRARY            .00602 RESIDENT,  &
          WINLOADPROCEDURE            .00603 RESIDENT,  &
          WINDELETEPROCEDURE          .00604 RESIDENT,  &
          WINSETMSGMODE               .00605 RESIDENT,  &
          WINSETSYNCHROMODE           .00606 RESIDENT,  &
          WINGETDLGMSG                .00607 RESIDENT,  &
          WINREGISTERUSERMSG          .00608 RESIDENT,  &
          WINQUERYANCHORBLOCK         .00609 RESIDENT,  &
          WINREGISTERUSERDATATYPE     .00612 RESIDENT,  &
          WINISWINDOWSHOWING          .00614 RESIDENT,  &
          WINLOADLIBRARY              .00615 RESIDENT,  &
          WINCREATEPOINTERINDIRECT    .00616 RESIDENT,  &
          WINQUERYPOINTERINFO         .00617 RESIDENT,  &
          WINGETERASEPS               .00624 RESIDENT,  &
          WINRELEASEERASEPS           .00625 RESIDENT,  &
          WINSTRETCHPOINTER           .00632 RESIDENT,  &
          WINSETPOINTEROWNER          .00633 RESIDENT,  &
          WINLOCKPOINTERUPDATE        .00639 RESIDENT,  &
          WINCHECKINPUT               .00640 RESIDENT,  &
          WINSETCLASSTHUNKPROC        .00959 RESIDENT,  &
          WINQUERYCLASSTHUNKPROC      .00960 RESIDENT,  &
          WINSETWINDOWTHUNKPROC       .00961 RESIDENT,  &
          WINQUERYWINDOWTHUNKPROC     .00962 RESIDENT,  &
          WINENUMPROPERTIES           .01052 RESIDENT,  &
          WINQUERYPROPERTY            .01053 RESIDENT,  &
          WINREMOVEPROPERTY           .01054 RESIDENT,  &
          WINSETPROPERTY              .01055 RESIDENT,  &
          WINENUMCLASSPROPERTIES      .01056 RESIDENT,  &
          WINQUERYCLASSPROPERTY       .01057 RESIDENT,  &
          WINREMOVECLASSPROPERTY      .01058 RESIDENT,  &
          WINSETCLASSPROPERTY         .01059 RESIDENT,  &
          WINSETLANGINFO              .01500 RESIDENT,  &
          WINQUERYLANGINFO            .01501 RESIDENT,  &
          WINSETKBDLAYER              .01502 RESIDENT,  &
          WINQUERYKBDLAYER            .01503 RESIDENT,  &
          WINSETLANGVIEWER            .01504 RESIDENT,  &
          WINQUERYLANGVIEWER          .01505 RESIDENT,  &
          WINPOUREVENT                .01600 RESIDENT,  &
          WINSETMSGQIMINFO            .01601 RESIDENT,  &
          WINQUERYMSGQIMINFO          .01602 RESIDENT,  &
          OLDWINQUERYPOINTERINFO      .00090,  &
          WINFORMATFRAME              .00142,  &
          WINSYNCSTARTPGM             .00197,  &
          WINSCREENSWITCH             .00198,  &
          WINRESETSYSTEM              .00199,  &
          WINQUERYHUNGPROCESS         .00200,  &
          WINLOADSTRINGTABLE          .00201,  &
          WINLOADVKEYGLYPHXLATETBL    .00202,  &
          WINLOADCHARXLATETBL         .00203,  &
          WINSETVKEYGLYPHXLATETBL     .00204,  &
          WINSETCHARXLATETBL          .00205,  &
          WINQUERYVKEYGLYPHXLATETBL   .00206,  &
          WINQUERYCHARXLATETBL        .00207,  &
          WINVKEYGLYPHCHARXLATE       .00208,  &
          WINVKEYTOSCANID             .00209,  &
          WINQUERYPROCESSCP           .00210,  &
          WINSETLASTERROR             .00242,  &
          FSRSEMENTER                 .00251,  &
          FSRSEMLEAVE                 .00252,  &
          FSRSEMEXIT                  .00253,  &
          FSRSEMCHECK                 .00254,  &
          FSRSEMENTERP                .00255,  &
          AABGETREG                   .00256,  &
          AABSETREG                   .00257,  &
          VALIDATESELECTOR            .00258,  &
          LOADMODULEHANDLE            .00259,  &
          GETSCREENSELECTOR           .00260,  &
          IDENTIFYCODESELECTOR        .00261,  &
          WINQUERYWINDOWSGID          .00262,  &
          _WINSETERRORINFO            .00263,  &
          WIN16INITIALIZESYSTEM       .00271,  &
          WINTERMINATESYSTEM          .00272,  &
          WIN16LOCKSTARTINPUT         .00273,  &
          WINSYSTEMSHUTDOWN           .00276,  &
          WINSENDQUEUEMSG             .00281,  &
          WINSETQUEUEPROC             .00282,  &
          WINDEFQUEUEPROC             .00283,  &
          WINCALLHELPHOOK             .00288,  &
          WINSETATOMTABLEOWNER        .00289,  &
          WINISSHUTTINGDOWN           .00290,  &
          WINTERMINATESHUTDOWN        .00291,  &
          VISREGIONCALLBACK           .00293,  &
          WINQUERYKBDLAYOUT           .00295,  &
          WINSETKBDLAYOUT             .00296,  &
          WIN16CANCELMODE             .00300,  &
          WINTHREADASSOCQUEUE         .00304,  &
          WINQUEUEFROMID              .00305,  &
          WINQUERYSENDMSG             .00306,  &
          WINREPLYMSG                 .00307,  &
          WINWAKETHREAD               .00308,  &
          WINLOCKINPUT                .00309,  &
          DUMWINCREATEHELPINSTANCE    .00311,  &
          DUMWINDESTROYHELPINSTANCE   .00312,  &
          DUMWINASSOCIATEHELPINSTANCE .00313,  &
          DUMWINCREATEHELPTABLE       .00314,  &
          DUMWINLOADHELPTABLE         .00315,  &
          DUMWINQUERYHELPINSTANCE     .00316,  &
          DUMMYHELPENTRY              .00322,  &
          GETPMDDCODESELECTOR         .00325,  &
          WINSEMENTER                 .00326,  &
          WINSEMLEAVE                 .00327,  &
          WINQUERYPWND                .00328,  &
          WINQUERYSTATE               .00329,  &
          WINLOADANIPOINTER           .00330,  &
          WINDESTROYANIPOINTER        .00331,  &
          WINSETANIPOINTER            .00332,  &
          WINENUMVKEYSCANIDS          .00333,  &
          WINSEMQUERY                 .00334,  &
          WINLOADTRANSLATIONTABLE     .00400,  &
          WINSETKBDLAYOUT2            .00401,  &
          WINSEAMLESSBOX              .00495,  &
          WINJIGGLEMOUSE              .00497,  &
          WINTRACKSEAMLESS            .00498,  &
          WINREGISTERSEAMLESSPROC     .00499,  &
          ABNORMALPROCESSEXIT         .00500,  &
          WINPROFCONTROL              .00508,  &
          DEBUGINPUTENABLE            .00509,  &
          DEBUGINPUT                  .00510,  &
          DEBUGOUTPUT                 .00511,  &
          DEBUGCURPOS                 .00512,  &
          DEBUGCLS                    .00513,  &
          WINDEBUGBREAK               .00514,  &
          DEBUGREDIRECT               .00515,  &
          INPUTGETDEVICEINFO          .00590,  &
          STARTTIMER                  .00600,  &
          DESTROYTIMERS               .00601,  &
          WINLANGSUPWINDOWPROC        .00610,  &
          WINLANGSUPDLGPROC           .00611,  &
          FARCALLHOOK                 .00613,  &
          WINSETMENUDATA              .00618,  &
          WINQUERYMENUDATA            .00619,  &
          WINMENUINDEXFROMID          .00620,  &
          WINFORCEMENUREDRAW          .00621,  &
          WINGETSCANSTATE             .00622,  &
          WINSETSCANSTATETABLE        .00623,  &
          WINSETWINDOWDC              .00626,  &
          WINTRANSLATECHAR            .00627,  &
          WINPORTHOLEUTIL             .00628,  &
          WINEXPLODEWINDOW            .00629,  &
          WINSETACCELTABLEVALUE       .00630,  &
          WINQUERYACCELTABLEVALUE     .00631,  &
          WINGETFRAMETREEPPSIZE       .00634,  &
          WINGETFRAMETREEPPS          .00635,  &
          WINSETFRAMETREEPPS          .00636,  &
          WIN16GETMINWINDOWVIEWER     .00637,  &
          WINQUERYWORKPLACEWINDOW     .00638,  &
          FARFLUSHBUFHOOK             .00641,  &
!endif
          $(ep)WinAddAtom                  .00700,  &
          $(ep)WinAlarm                    .00701,  &
          $(ep)WinBeginEnumWindows         .00702,  &
          $(ep)WinBeginPaint               .00703,  &
          $(ep)WinCalcFrameRect            .00704,  &
          $(ep)WinCancelShutdown           .00705,  &
          $(ep)WinCloseClipbrd             .00707,  &
          $(ep)WinCompareStrings           .00708,  &
          $(ep)WinCopyAccelTable           .00709,  &
          $(ep)WinCopyRect                 .00710,  &
          $(ep)WinCpTranslateChar          .00711,  &
          $(ep)WinCpTranslateString        .00712,  &
          $(ep)WinCreateAccelTable         .00713,  &
          $(ep)WinCreateAtomTable          .00714,  &
          $(ep)WinCreateCursor             .00715,  &
          $(ep)WinCreatePointer            .00717,  &
          $(ep)WinDdeInitiate              .00718,  &
          $(ep)WinDdePostMsg               .00719,  &
          $(ep)WinDdeRespond               .00720,  &
          $(ep)WinDeleteAtom               .00721,  &
          $(ep)WinDeleteLibrary            .00722,  &
          $(ep)WinDestroyAccelTable        .00723,  &
          $(ep)WinDestroyAtomTable         .00724,  &
          $(ep)WinDestroyCursor            .00725,  &
          $(ep)WinDestroyPointer           .00727,  &
          $(ep)WinDismissDlg               .00729,  &
          $(ep)WinDrawBitmap               .00730,  &
          $(ep)WinDrawBorder               .00731,  &
          $(ep)WinDrawPointer              .00732,  &
          $(ep)WinEmptyClipbrd             .00733,  &
          $(ep)WinEnablePhysInput          .00734,  &
          $(ep)WinEnableWindow             .00735,  &
          $(ep)WinEnableWindowUpdate       .00736,  &
          $(ep)WinEndEnumWindows           .00737,  &
          $(ep)WinEndPaint                 .00738,  &
          $(ep)WinEnumClipbrdFmts          .00739,  &
          $(ep)WinEnumDlgItem              .00740,  &
          $(ep)WinEqualRect                .00741,  &
          $(ep)WinExcludeUpdateRegion      .00742,  &
          $(ep)WinFillRect                 .00743,  &
          $(ep)WinFindAtom                 .00744,  &
          $(ep)WinFlashWindow              .00745,  &
          $(ep)WinFocusChange              .00746,  &
          $(ep)WinFreeErrorInfo            .00748,  &
          $(ep)WinGetClipPS                .00749,  &
          $(ep)WinGetCurrentTime           .00750,  &
          $(ep)WinGetErrorInfo             .00751,  &
          $(ep)WinGetKeyState              .00752,  &
          $(ep)WinGetLastError             .00753,  &
          $(ep)WinGetMaxPosition           .00754,  &
          $(ep)WinGetMinPosition           .00755,  &
          $(ep)WinGetNextWindow            .00756,  &
          $(ep)WinGetPS                    .00757,  &
          $(ep)WinGetPhysKeyState          .00758,  &
          $(ep)WinGetScreenPS              .00759,  &
          $(ep)WinGetSysBitmap             .00760,  &
          $(ep)WinInSendMsg                .00761,  &
          $(ep)WinInflateRect              .00762,  &
          $(ep)WinIntersectRect            .00764,  &
          $(ep)WinInvalidateRect           .00765,  &
          $(ep)WinInvalidateRegion         .00766,  &
          $(ep)WinInvertRect               .00767,  &
          $(ep)WinIsChild                  .00768,  &
          $(ep)WinIsPhysInputEnabled       .00769,  &
          $(ep)WinIsRectEmpty              .00770,  &
          $(ep)WinIsThreadActive           .00771,  &
          $(ep)WinIsWindow                 .00772,  &
          $(ep)WinIsWindowEnabled          .00773,  &
          $(ep)WinIsWindowShowing          .00774,  &
          $(ep)WinIsWindowVisible          .00775,  &
          $(ep)WinLoadAccelTable           .00776,  &
          $(ep)WinLoadLibrary              .00777,  &
          $(ep)WinLoadMenu                 .00778,  &
          $(ep)WinLoadMessage              .00779,  &
          $(ep)WinLoadPointer              .00780,  &
          $(ep)WinLoadString               .00781,  &
          $(ep)WinLockVisRegions           .00782,  &
          $(ep)WinLockWindowUpdate         .00784,  &
          $(ep)WinMakePoints               .00785,  &
          $(ep)WinMakeRect                 .00786,  &
          $(ep)WinMapDlgPoints             .00787,  &
          $(ep)WinMapWindowPoints          .00788,  &
          $(ep)WinMessageBox               .00789,  &
          $(ep)WinMsgSemWait               .00790,  &
          $(ep)WinNextChar                 .00791,  &
          $(ep)WinOffsetRect               .00792,  &
          $(ep)WinOpenClipbrd              .00793,  &
          $(ep)WinOpenWindowDC             .00794,  &
          $(ep)WinPrevChar                 .00795,  &
          $(ep)WinProcessDlg               .00796,  &
          $(ep)WinPtInRect                 .00797,  &
          $(ep)WinQueryAccelTable          .00798,  &
          $(ep)WinQueryActiveWindow        .00799,  &
          $(ep)WinQueryAnchorBlock         .00800,  &
          $(ep)WinQueryAtomLength          .00801,  &
          $(ep)WinQueryAtomName            .00802,  &
          $(ep)WinQueryAtomUsage           .00803,  &
          $(ep)WinQueryCapture             .00804,  &
          $(ep)WinQueryClassName           .00805,  &
          $(ep)WinQueryClipbrdData         .00806,  &
          $(ep)WinQueryClipbrdFmtInfo      .00807,  &
          $(ep)WinQueryClipbrdOwner        .00808,  &
          $(ep)WinQueryClipbrdViewer       .00809,  &
          $(ep)WinQueryCp                  .00810,  &
          $(ep)WinQueryCpList              .00811,  &
          $(ep)WinQueryCursorInfo          .00812,  &
          $(ep)WinQueryDesktopWindow       .00813,  &
          $(ep)WinQueryDlgItemShort        .00814,  &
          $(ep)WinQueryDlgItemText         .00815,  &
          $(ep)WinQueryDlgItemTextLength   .00816,  &
          $(ep)WinQueryFocus               .00817,  &
          $(ep)WinQueryMsgPos              .00818,  &
          $(ep)WinQueryMsgTime             .00819,  &
          $(ep)WinQueryObjectWindow        .00820,  &
          $(ep)WinQueryPointer             .00821,  &
          $(ep)WinQueryPointerInfo         .00822,  &
          $(ep)WinQueryPointerPos          .00823,  &
          $(ep)WinQueryQueueInfo           .00824,  &
          $(ep)WinQueryQueueStatus         .00825,  &
          $(ep)WinQuerySysColor            .00826,  &
          $(ep)WinQuerySysModalWindow      .00827,  &
          $(ep)WinQuerySysPointer          .00828,  &
          $(ep)WinQuerySysValue            .00829,  &
          $(ep)WinQuerySystemAtomTable     .00830,  &
          $(ep)WinQueryUpdateRect          .00831,  &
          $(ep)WinQueryUpdateRegion        .00832,  &
          $(ep)WinQueryVersion             .00833,  &
          $(ep)WinQueryWindow              .00834,  &
          $(ep)WinQueryWindowDC            .00835,  &
          $(ep)WinQueryWindowPos           .00837,  &
          $(ep)WinQueryWindowProcess       .00838,  &
          $(ep)WinQueryWindowPtr           .00839,  &
          $(ep)WinQueryWindowRect          .00840,  &
          $(ep)WinQueryWindowText          .00841,  &
          $(ep)WinQueryWindowTextLength    .00842,  &
          $(ep)WinQueryWindowULong         .00843,  &
          $(ep)WinQueryWindowUShort        .00844,  &
          $(ep)WinRegisterUserDatatype     .00845,  &
          $(ep)WinRegisterUserMsg          .00846,  &
          $(ep)WinReleasePS                .00848,  &
          $(ep)WinScrollWindow             .00849,  &
          $(ep)WinSetAccelTable            .00850,  &
          $(ep)WinSetActiveWindow          .00851,  &
          $(ep)WinSetCapture               .00852,  &
          $(ep)WinSetClassMsgInterest      .00853,  &
          $(ep)WinSetClipbrdData           .00854,  &
          $(ep)WinSetClipbrdOwner          .00855,  &
          $(ep)WinSetClipbrdViewer         .00856,  &
          $(ep)WinSetCp                    .00857,  &
          $(ep)WinSetDlgItemShort          .00858,  &
          $(ep)WinSetDlgItemText           .00859,  &
          $(ep)WinSetFocus                 .00860,  &
          $(ep)WinSetMsgInterest           .00861,  &
          $(ep)WinSetMsgMode               .00862,  &
          $(ep)WinSetMultWindowPos         .00863,  &
          $(ep)WinSetOwner                 .00864,  &
          $(ep)WinSetParent                .00865,  &
          $(ep)WinSetPointer               .00866,  &
          $(ep)WinSetPointerPos            .00867,  &
          $(ep)WinSetRect                  .00868,  &
          $(ep)WinSetRectEmpty             .00869,  &
          $(ep)WinSetSynchroMode           .00870,  &
          $(ep)WinSetSysColors             .00871,  &
          $(ep)WinSetSysModalWindow        .00872,  &
          $(ep)WinSetSysValue              .00873,  &
          $(ep)WinSetWindowBits            .00874,  &
          $(ep)WinSetWindowPos             .00875,  &
          $(ep)WinSetWindowPtr             .00876,  &
          $(ep)WinSetWindowText            .00877,  &
          $(ep)WinSetWindowULong           .00878,  &
          $(ep)WinSetWindowUShort          .00879,  &
          $(ep)WinShowCursor               .00880,  &
          $(ep)WinShowPointer              .00881,  &
          $(ep)WinShowTrackRect            .00882,  &
          $(ep)WinShowWindow               .00883,  &
          $(ep)WinStartTimer               .00884,  &
          $(ep)WinStopTimer                .00885,  &
          $(ep)WinSubstituteStrings        .00886,  &
          $(ep)WinSubtractRect             .00887,  &
          $(ep)WinTrackRect                .00890,  &
          $(ep)WinUnionRect                .00891,  &
          $(ep)WinUpdateWindow             .00892,  &
          $(ep)WinUpper                    .00893,  &
          $(ep)WinUpperChar                .00894,  &
          $(ep)WinValidateRect             .00895,  &
          $(ep)WinValidateRegion           .00896,  &
          $(ep)WinWaitMsg                  .00897,  &
          $(ep)WinWindowFromDC             .00898,  &
          $(ep)WinWindowFromID             .00899,  &
          $(ep)WinWindowFromPoint          .00900,  &
          $(ep)WinBroadcastMsg             .00901,  &
          $(ep)WinPostQueueMsg             .00902,  &
          $(ep)WinSendDlgItemMsg           .00903,  &
          $(ep)WinTranslateAccel           .00904,  &
          $(ep)WinCallMsgFilter            .00905,  &
          $(ep)WinCreateFrameControls      .00906,  &
          $(ep)WinCreateMenu               .00907,  &
          $(ep)WinCreateWindow             .00909,  &
          $(ep)WinDefDlgProc               .00910,  &
          $(ep)WinDrawText                 .00913,  &
          $(ep)WinGetDlgMsg                .00914,  &
          $(ep)WinMsgMuxSemWait            .00916,  &
          $(ep)WinMultWindowFromIDs        .00917,  &
          $(ep)WinPeekMsg                  .00918,  &
          $(ep)WinPostMsg                  .00919,  &
          $(ep)WinSetKeyboardStateTable    .00921,  &
          $(ep)WinCreateDlg                .00922,  &
          $(ep)WinDlgBox                   .00923,  &
          $(ep)WinLoadDlg                  .00924,  &
          $(ep)WinQueryClassInfo           .00925,  &
          $(ep)WinReleaseHook              .00927,  &
          $(ep)WinSetHook                  .00928,  &
          $(ep)WinSubclassWindow           .00929,  &
          $(ep)WinSetClassThunkProc        .00930,  &
          $(ep)WinQueryClassThunkProc      .00931,  &
          $(ep)WinSetWindowThunkProc       .00932,  &
          $(ep)WinQueryWindowThunkProc     .00933,  &
          $(ep)WinQueryWindowModel         .00934,  &
          $(ep)WinSetDesktopBkgnd          .00935,  &
          $(ep)WinQueryDesktopBkgnd        .00936,  &
          $(ep)WinPopupMenu                .00937,  &
          $(ep)WinSetPresParam             .00938,  &
          $(ep)WinQueryPresParam           .00939,  &
          $(ep)WinRemovePresParam          .00940,  &
          $(ep)WinRealizePalette           .00941,  &
          $(ep)WinCreatePointerIndirect    .00942,  &
          $(ep)WinSaveWindowPos            .00943,  &
          $(ep)WINCREATEFARHEAP            .00947,  &
          $(ep)WINDESTROYFARHEAP           .00948,  &
          $(ep)WINALLOCFARMEM              .00949,  &
          $(ep)WINFREEFARMEM               .00950,  &
          $(ep)WINREALLOCFARMEM            .00951,  &
          $(ep)WinGetErasePS               .00952,  &
          $(ep)WinReleaseErasePS           .00953,  &
          $(ep)DEBUG32INPUT                .00954,  &
          $(ep)DEBUG32OUTPUT               .00955,  &
          $(ep)DEBUG32CURPOS               .00956,  &
          $(ep)DEBUG32CLS                  .00957,  &
          $(ep)Win32DebugBreak             .00958,  &
          $(ep)WinSystemShutdown           .00963,  &
          $(ep)WinBuildPtrHandle           .00964,  &
          $(ep)WinExplodeWindow            .00965,  &
          $(ep)WinSetAccelTableValue       .00966,  &
          $(ep)WinQueryAccelTableValue     .00967,  &
          $(ep)WinStretchPointer           .00968,  &
          $(ep)AAB32GETREG                 .00969,  &
          $(ep)AAB32SETREG                 .00970,  &
          $(ep)WinSetPointerOwner          .00971,  &
          $(ep)WinGetFrameTreePPSize       .00972,  &
          $(ep)WinGetFrameTreePPs          .00973,  &
          $(ep)WinSetFrameTreePPs          .00974,  &
          $(ep)WinQueryProcessCP           .00975,  &
          $(ep)WinVisRegionNotify          .00976,  &
          $(ep)WinSetErrorInfo             .00977,  &
          $(ep)WinWaitEventSem             .00978,  &
          $(ep)WinRequestMutexSem          .00979,  &
          $(ep)WinWaitMuxWaitSem           .00980,  &
!ifndef TARGETBLD
          WINSETSYSCLIPBRDVIEWER      .00981,  &
!endif
          $(ep)WinSetSysClipbrdViewer      .00982,  &
          $(ep)WinSemQuery                 .00983,  &
          $(ep)WinSemEnter                 .00984,  &
          $(ep)WinSemLeave                 .00985,  &
          $(ep)WinLoadProcedure            .00986,  &
          $(ep)WinDeleteProcedure          .00987,  &
          $(ep)WinMoveCursor               .00988,  &
          $(ep)WinQuerySendMsg             .00990,  &
          $(ep)WinReplyMsg                 .00991,  &
          $(ep)WinWakeThread               .00992,  &
          $(ep)WinQueueFromID              .00993,  &
          $(ep)WinThreadAssocQueue         .00994,  &
          $(ep)WinLockInput                .00995,  &
          $(ep)WinSetSysFont               .00996,  &
          $(ep)WinLockPointerUpdate        .00997,  &
          $(ep)WinCheckInput               .00998,  &
          $(ep)Far32LockupHook             .00999,  &
          $(ep)WinQueryVisibleRegion       .01000,  &
          $(ep)WinSetVisibleRegionNotify   .01001,  &
          $(ep)WinSetSysPointerData        .01002,  &
          $(ep)WinQuerySysPointerData      .01003,  &
          $(ep)WinSeamlessBox              .01004,  &
          $(ep)WinJiggleMouse              .01005,  &
          $(ep)WinTrackSeamless            .01006,  &
          $(ep)WinRegisterSeamlessProc     .01007,  &
          $(ep)WinSetCharXlateTbl          .01008,  &
          $(ep)WinMspInit                  .01009,  &
          $(ep)WinMspAlloc                 .01010,  &
          $(ep)WinMspFree                  .01011,  &
          $(ep)ThkDos16SetFgnd             .01012,  &
          $(ep)InputGetDeviceInfo          .01013,  &
          $(ep)WinRegisterPen              .01014,  &
          $(ep)WinMessageBox2              .01015,  &
          $(ep)fPenAvail                   .01026,  &
          $(ep)WinDrawTabbedText           .01027,  &
          $(ep)PMREQUESTMUTEXSEM           .01028,  &
          $(ep)PMRELEASEMUTEXSEM           .01029,  &
          $(ep)WinQueryPointerClipRect     .01030,  &
          $(ep)WinSetPointerClipRect       .01031,  &
          $(ep)WinWaitMsgTimeout           .01033,  &
          $(ep)WinIsWindowOfClass          .01034,  &
          $(ep)WinSetAtomTableOwner        .01035,  &
          $(ep)WinXxCreateHeap             .01036,  &
          $(ep)WinXxDestroyHeap            .01037,  &
          $(ep)WinXxAllocMem               .01038,  &
          $(ep)WinXxFreeMem                .01039,  &
          $(ep)WinXxAllocFill              .01040,  &
          $(ep)WinXxReallocMem             .01041,  &
          $(ep)WinXxQueryMemSize           .01042,  &
          $(ep)WinSetClipRegion            .01043,  &
          $(ep)WinQueryClipRegion          .01044,  &
          $(ep)Win32AddClipbrdViewer       .01045,  &
          $(ep)Win32RemoveClipbrdViewer    .01046,  &
          $(ep)Win32QueryClipbrdViewerChain .01047,  &
          $(ep)Win32IncrementAtomUsage     .01048,  &
          $(ep)DaxQueryOpenClipbrdWindow   .01049,  &
          $(ep)WinSetDaxData               .01050,  &
          $(ep)WinQueryDaxData             .01051,  &
          $(ep)Win32SetKbdLayout           .01060,  &
          $(ep)Win32GetAFCValue            .01061,  &
          $(ep)Win32SetAFCValue            .01062,  &
          $(ep)WinLoadVkeyGlyphXlatetbl    .01063,  &
          $(ep)WinSetVKeyGlyphXlatetbl     .01064,  &
          $(ep)WinQueryVKeyGlyphXlatetbl   .01065,  &
          $(ep)WinTrackWindow              .01066,  &
          $(ep)WinSemEnterTimeout          .01067,  &
          $(ep)WinSetDesktopWorkArea       .01068,  &
          $(ep)WinQueryDesktopWorkArea     .01069,  &
          $(ep)Win32TranslateChar2         .01070,  &
          $(ep)Win32WaitForIdleThread      .01071,  &
          $(ep)WinXXCreateHeap2            .01072,  &
          $(ep)WinQuerySharedHeapData      .01073,  &
          $(ep)Win32QueryActiveOtherWindow .01074,  &
          $(ep)Win32EnumVkeyScanIDs        .01075,  &
#
          $(ep)DaxCreateCaret              .10000,  &
          $(ep)DaxDestroyCaret             .10001,  &
          $(ep)DaxGetCaretBlinkTime        .10002,  &
          $(ep)DaxHideCaret                .10004,  &
          $(ep)DaxSetCaretBlinkTime        .10005,  &
          $(ep)DaxShowCaret                .10007,  &
          $(ep)DaxShowCursor               .10018,  &
          $(ep)DaxSwapMouseButton          .10019,  &
          $(ep)LookupAtom                  .10020,  &
          $(ep)DaxOpenClipbrd              .10021

DEST     = os2$(SEP)dll

!include $(%ROOT)tools/mk/build.mk

.c: $(SRCDIR)

.asm: $(SRCDIR)
