/*!
 * @file msgprof.c
 * @brief Message Profiler Utility (MSGPROF) Clone.
 *
 * Scans source files (ASM or C) for message identifiers and generates
 * a control file (.PRO) for the MSGEXTRT utility.
 */

/***************************************************************************
 * msgprof.c -- Message Profiler Utility (MSGPROF) Clone
 * =========================================================================
 * Version 1.0       Yuri Prokushev [yuri.prokushev@gmail.com]
 *                   December 2026
 * =========================================================================
 * Description: Scans source files (ASM or C) for message identifiers
 *              (TXT_*, MSG_*, Dos* API calls) and generates a control
 *              file (.PRO) for the MSGEXTRT utility.
 *
 * Based on analysis of original IBM/Microsoft MSGPROF v1.4 texts from DDK binary:
 *   MS Run-Time Library - Copyright (c) 1988, Microsoft Corp
 *   @(#)msgprof.c  1.1 89/07/17
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 ***************************************************************************/

/*
 * 14 Dec 2026  Initial implementation.
 *              Things not supported:
 *              - /DBCS
 *              - /REM (unknown purpose)
 */

#define INCL_DOSNLS /* National Language Support values */
#include  <os2.h>
#include  <stdio.h>
#include  <stdlib.h>
#include  <string.h>
#include  <ctype.h>
#ifndef UNIX
#include  <io.h>
#else
#include  <dirent.h>
#endif
#include  <fcntl.h>
#include  <sys/stat.h>
#include  <unistd.h>
#include  <malloc.h>
#include  "mkmsgf.h"
#include  "mkmsgerr.h"
#include  "version.h"
#include  "dlist.h"

#ifndef DATE
/*!
@def DATE
@brief Compilation date string.
*/
#define DATE __DATE__
#endif

/* ====================================================================== */
/* Constants and Definitions                                              */
/* ====================================================================== */

/*!
 * @def MAX_IDENT_LEN
 * @brief Maximum length of a message identifier string.
 */
#define MAX_IDENT_LEN 81

/*!
 * @def MAX_MSGID_LEN
 * @brief Maximum length of a message ID in the control file (e.g., "DOS0032").
 */
#define MAX_MSGID_LEN 8

/*!
 * @def DEFAULT_HEADER
 * @brief Default header/prefix for message identifiers.
 */
#define DEFAULT_HEADER "DOS"

/*!
 * @def DEFAULT_MSGFILE
 * @brief Default message file name.
 */
#define DEFAULT_MSGFILE "OSO001.MSG"

/*!
 * @def SCAN_TXT
 * @brief Scan mode: search for TXT_ prefixed identifiers.
 */
#define SCAN_TXT 0x01

/*!
 * @def SCAN_MSG
 * @brief Scan mode: search for MSG_ prefixed identifiers.
 */
#define SCAN_MSG 0x02

/*!
 * @def SCAN_DOS
 * @brief Scan mode: search for Dos* API calls.
 */
#define SCAN_DOS 0x04

/*!
 * @def SRC_ASM
 * @brief Source file type: assembler.
 */
#define SRC_ASM 1

/*!
 * @def SRC_C
 * @brief Source file type: C.
 */
#define SRC_C 2

/* ====================================================================== */
/* DOS API Function Table for /DOS mode                                   */
/* ====================================================================== */

/*!
 * @struct dos_api_entry
 * @brief Entry in the DOS API function table.
 *
 * Stores the function name and its associated message number.
 * The message number mapping is based on the original MSGPROF binary analysis.
 */
typedef struct dos_api_entry {
    char name[24];  /*!< Function name (e.g., "DOSALLOCSEG") */
    int  msgnum;    /*!< Associated message number, 0 if none */
} DOS_API_ENTRY;

/*!
 * @brief Table of DOS API functions recognized by /DOS scan mode.
 *
 * This table is extracted from the original MSGPROF binary strings.
 * Message numbers are placeholders where exact mapping is unknown.
 */
static DOS_API_ENTRY dos_api_table[] = {
    {"DOSALLOCSEG",      0},
    {"DOSBEEP",          0},
    {"DOSCASMAP",        0},
    {"DOSCHDIR",         0},
    {"DOSCHGFILEPTR",    0},
    {"DOSCLOSE",         0},
    {"DOSCOLLATE",       0},
    {"DOSCWAIT",         0},
    {"DOSDELETE",        0},
    {"DOSDEVCONFIG",     0},
    {"DOSDEVIOCTL",      0},
    {"DOSDUPHANDLE",     0},
    {"DOSERROR",         0},
    {"DOSEXECPGM",       0},
    {"DOSEXIT",          0},
    {"DOSFILELOCKS",     0},
    {"DOSFINDCLOSE",     0},
    {"DOSFINDFIRST",     0},
    {"DOSFINDNEXT",      0},
    {"DOSFREESEG",       0},
    {"DOSGETCTRYINFO",   0},
    {"DOSGETDATETIME",   0},
    {"DOSGETDBCSEV",     0},
    {"DOSGETENV",        0},
    {"DOSGETHUGESHIFT",  0},
    {"DOSGETMACHINEMODE",0},
    {"DOSGETMESSAGE",    0},
    {"DOSGETSPECCHAR",   0},
    {"DOSGETVERSION",    0},
    {"DOSHOLDSIGNAL",    0},
    {"DOSINSMESSAGE",    0},
    {"DOSMKDIR",         0},
    {"DOSMOVE",          0},
    {"DOSNEWSIZE",       0},
    {"DOSOPEN",          0},
    {"DOSPHYSICALDISK",  0},
    {"DOSPUTMESSAGE",    0},
    {"DOSQCURDIR",       0},
    {"DOSQCURDISK",      0},
    {"DOSQFILEINFO",     0},
    {"DOSQFILEMODE",     0},
    {"DOSQFSINFO",       0},
    {"DOSQVERIFY",       0},
    {"DOSREAD",          0},
    {"DOSREALLOCHUGE",   0},
    {"DOSREALLOCSEG",    0},
    {"DOSRMDIR",         0},
    {"DOSSELECTDISK",    0},
    {"DOSSETCTRYCODE",   0},
    {"DOSSETDATETIME",   0},
    {"DOSSETFHANDSTATE", 0},
    {"DOSSETFILEINFO",   0},
    {"DOSSETFILEMODE",   0},
    {"DOSSETFSINFO",     0},
    {"DOSSETSIGHANDLER", 0},
    {"DOSSETVERIFY",     0},
    {"DOSWRITE",         0},
    {"",                 0}  /* End of table marker */
};


/* ====================================================================== */
/* MSGPROF-specific structure                                             */
/* ====================================================================== */

/*!
 * @struct msgprofinfo
 * @brief Main structure holding all MSGPROF processing information.
 */
typedef struct msgprofinfo {
    char infile[_MAX_PATH];       /*!< Input source file path */
    char outfile[_MAX_PATH];      /*!< Output control file path (.PRO) */
    char msgfile[_MAX_PATH];      /*!< Message file path for control file */
    char include[_MAX_PATH];      /*!< Additional include search path */
    char msgdir[_MAX_PATH];       /*!< MSG files directory */
    char header[8];               /*!< Header/prefix for output IDs */
    char indrive[_MAX_DRIVE];     /*!< Input file drive */
    char indir[_MAX_DIR];         /*!< Input file directory */
    char infname[_MAX_FNAME];     /*!< Input file name without extension */
    char inext[_MAX_EXT];         /*!< Input file extension */
    int  scan_mode;               /*!< Scan mode flags (SCAN_TXT/SCAN_MSG/SCAN_DOS) */
    int  src_type;                /*!< Source type (SRC_ASM or SRC_C) */
    int  verbose;                 /*!< Verbose output flag */
    DLIST msgids;                 /*!< List of found message IDs */
    DLIST identmap;               /*!< Identifier-to-number mapping list */
} MSGPROFINFO;

/*!
 * @enum msgprof_optid
 * @brief Internal identifiers of the recognized command line options.
 */
typedef enum msgprof_optid {
    OPT_ASM = 0,   /*!< /ASM  - source file is assembler */
    OPT_DOS,       /*!< /DOS  - scan for Dos* API calls */
    OPT_TXT,       /*!< /TXT  - scan for TXT_ identifiers */
    OPT_MSG,       /*!< /MSG  - scan for MSG_ identifiers */
    OPT_REM,       /*!< /REM  - purpose unknown, ignored */
    OPT_DBCS,      /*!< /DBCS - double byte range, not supported */
    OPT_INCLUDE,   /*!< /I    - include file search path */
    OPT_MSGDIR,    /*!< /P    - message file directory */
    OPT_OUTPUT,    /*!< /O    - output control file */
    OPT_VERBOSE,   /*!< /V    - verbose output */
    OPT_HEADER     /*!< /H    - message identifier header */
} MSGPROF_OPTID;

/*!
 * @struct msgprof_opt
 * @brief Description of one recognized command line option.
 */
typedef struct msgprof_opt {
    const char *name;  /*!< Option name without the leading prefix */
    int takes_arg;     /*!< Non-zero if the option requires a value */
    int id;            /*!< Internal option identifier */
} MSGPROF_OPT;

/* ====================================================================== */
/* Function Prototypes                                                    */
/* ====================================================================== */

/*!
 * @brief Process command line parameters and execute the profiling.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return 0 on success, error code on failure.
 */
int processparams(int argc, char *argv[]);

/*!
 * @brief Parse include files to build identifier-to-number mapping.
 * @param[in,out] info MSGPROF info structure.
 * @return 0 on success, error code on failure.
 */
int parseincludes(MSGPROFINFO *info);

/*!
 * @brief Parse an ASM include file (.inc) for identifier definitions.
 * @param[in,out] info     MSGPROF info structure.
 * @param[in]     filename Full path to the .inc file.
 * @return 0 on success, error code on failure.
 */
int parseincfile(MSGPROFINFO *info, char *filename);

/*!
 * @brief Parse a C header file (.h) for identifier definitions.
 * @param[in,out] info     MSGPROF info structure.
 * @param[in]     filename Full path to the .h file.
 * @return 0 on success, error code on failure.
 */
int parsehfile(MSGPROFINFO *info, char *filename);

/*!
 * @brief Scan the source file for message identifiers.
 * @param[in,out] info MSGPROF info structure.
 * @return 0 on success, error code on failure.
 */
int scansource(MSGPROFINFO *info);

/*!
 * @brief Scan source file for identifiers with a given prefix.
 * @param[in,out] info   MSGPROF info structure.
 * @param[in]     fp     File pointer to the source file.
 * @param[in]     prefix Prefix string to search for.
 * @return 0 on success, error code on failure.
 */
int scanforprefix(MSGPROFINFO *info, FILE *fp, char *prefix);

/*!
 * @brief Scan source file for DOS API function calls.
 * @param[in,out] info MSGPROF info structure.
 * @param[in]     fp   File pointer to the source file.
 * @return 0 on success, error code on failure.
 */
int scanfordosapi(MSGPROFINFO *info, FILE *fp);

/*!
 * @brief Find the message number for a given identifier.
 * @param[in,out] info  MSGPROF info structure.
 * @param[in]     ident Identifier string to look up.
 * @return Message number if found.
 * @retval 0 Identifier not found in mapping.
 */
int findmsgnumber(MSGPROFINFO *info, char *ident);

/*!
 * @brief Add a message number to the output list.
 * @param[in,out] info   MSGPROF info structure.
 * @param[in]     msgnum Message number to add.
 */
void addmsgid(MSGPROFINFO *info, int msgnum);

/*!
 * @brief Write the control file (.PRO) output.
 * @param[in,out] info MSGPROF info structure.
 * @return 0 on success, error code on failure.
 */
int writecontrol(MSGPROFINFO *info);

/*!
 * @brief Determine source file type from extension.
 * @param[in,out] info MSGPROF info structure.
 * @return 0 on success.
 */
int determine_srctype(MSGPROFINFO *info);

/*!
 * @brief Print the long usage text (heading + short + long).
 */
void usagelong(void);

/*!
 * @brief Print the program heading.
 */
void prgheading(void);

/*!
 * @brief Print the short usage line.
 */
void helpshort(void);

/*!
 * @brief Print the long usage/help text.
 */
void helplong(void);

/*!
 * @brief Print a standard error message and exit.
 * @param[in] exnum   Error number.
 * @param[in] dispmsg Human-readable error message.
 */
void ProgError(int exnum, char *dispmsg);

#if WATCOMC <= 1290
/*!
 * @brief Replacement getline() for Watcom C versions <= 1290.
 *
 * Reads a line from a stream into a dynamically allocated buffer.
 * @param[in,out] lineptr Pointer to the buffer pointer.
 * @param[in,out] n       Pointer to the buffer size.
 * @param[in]     stream  Input stream.
 * @return Number of characters read, or -1 on error or EOF.
 * @retval -1  End of file, read error, or invalid argument.
 */
int getline(char **lineptr, unsigned int *n, FILE *stream);

#ifdef MAX_CANON
#undef MAX_CANON
#endif

/*!
 * @def MAX_CANON
 *@brief Minimum buffer increment for the replacement getline().
 */
#define MAX_CANON 64

int
getline(lineptr, n, stream)
char **lineptr;
unsigned int *n;
FILE *stream;
{
    int nchars_avail;
    char *read_pos;

    if (!lineptr || !n || !stream)
        return -1;

    nchars_avail = *n;
    if (!*lineptr)
    {
        if (!(*lineptr = malloc(MAX_CANON)))
            return -1;
        *n = nchars_avail = MAX_CANON;
    }

    read_pos = *lineptr;

    for (;;)
    {
        register char c = getc(stream);

        if (nchars_avail < 1)
        {
            if (*n > MAX_CANON)
            {
                nchars_avail = *n;
                *n *= 2;
            }
            else
            {
                nchars_avail = MAX_CANON;
                *n += MAX_CANON;
            }
            *lineptr = realloc(*lineptr, *n);
            read_pos = *lineptr + (*n - nchars_avail);
        }

        if (feof(stream) || ferror(stream))
        {
            if (read_pos == *lineptr)
                return -1;
            else
                break;
        }

        *read_pos++ = c;
        nchars_avail--;

        if (c == '\n')
            break;
    }

    *read_pos = '\0';
    return (*n - nchars_avail);
}
#endif

/* ====================================================================== */
/* Main entry point                                                       */
/* ====================================================================== */

/*!
 * @brief Program entry point.
 *
 * Handles command line arguments and dispatches processing.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Process exit status.
 */
int main(int argc, char *argv[])
{
    /* No args - print usage and exit */
    if (argc == 1)
    {
        prgheading();
        helpshort();
        exit(MKMSG_NOERROR);
    }

    processparams(argc, argv);
    exit(MKMSG_NOERROR);
}

/* ====================================================================== */
/* Command line processing                                                */
/* ====================================================================== */

/*!
 * @brief Process command line parameters and execute the profiling.
 *
 * Parses all command line options in a single pass, so switches and
 * file names may appear in any order. Determines scan mode, processes
 * include files for identifier mapping, scans the source file, and
 * generates the control file output.
 * @param[in] argc Argument count.
 * @param[in] argv Argument vector.
 * @return Error code, 0 on success.
 * @retval MKMSG_NOERROR Processing completed successfully.
 * @retval MKMSG_NOINPUT_ERROR No input file name was supplied.
 */
int processparams(int argc, char *argv[])
{
    unsigned long rc = 0;         /* return code */
    unsigned long dlrc = 0;       /* dlist return code */
    int txt_set = 0;              /* /TXT flag set */
    int msg_set = 0;              /* /MSG flag set */
    MSGPROFINFO info;             /* main info structure */
    int i;                        /* argument index */
    int j;                        /* option table index */
    int matches;                  /* number of matching option names */
    int match;                    /* index of matched option name */
    size_t wlen;                  /* length of the option word */
    size_t nlen;                  /* length of the option name */
    char *arg;                    /* current argument */
    char *word;                   /* option word without prefix */
    char *value;                  /* attached option value */
    char *msgdir_env;             /* MSGDIR environment value */

    /* Option table. Names may be abbreviated uniquely. */
    static const MSGPROF_OPT opt_table[] = {
        {"ASM",  0, OPT_ASM},
        {"DOS",  0, OPT_DOS},
        {"TXT",  0, OPT_TXT},
        {"MSG",  0, OPT_MSG},
        {"REM",  0, OPT_REM},
        {"DBCS", 1, OPT_DBCS},
        {"I",    1, OPT_INCLUDE},
        {"P",    1, OPT_MSGDIR},
        {"O",    1, OPT_OUTPUT},
        {"V",    0, OPT_VERBOSE},
        {"H",    1, OPT_HEADER}
    };

    /* Initialize structure */
    memset(&info, 0, sizeof(MSGPROFINFO));
    info.scan_mode = 0;
    info.verbose = 0;
    info.src_type = 0;
    strcpy(info.header, DEFAULT_HEADER);

    /* Single pass over the arguments: a leading '/' or '-' marks a
     * switch, everything else is a positional file name. The value
     * of an option may be attached (/IC:\dir, /O:file) or separate. */
    for (i = 1; i < argc; i++)
    {
        arg = argv[i];

#ifndef UNIX
        if (arg[0] != '/' && arg[0] != '-')
#else
        if (arg[0] != '-')
#endif
        {
            if (info.infile[0] == '\0')
            {
                strncpy(info.infile, arg, sizeof(info.infile) - 1);
            }
            else if (info.msgfile[0] == '\0')
            {
                strncpy(info.msgfile, arg, sizeof(info.msgfile) - 1);
            }
            else
            {
                ProgError(MKMSG_GETOPT_ERROR,
                          "MSGPROF: Too many file names");
            }
            continue;
        }

        word = arg + 1;
        if (word[0] == '\0')
        {
            ProgError(MKMSG_GETOPT_ERROR,
                      "MSGPROF: Syntax error unknown option");
        }

        if (word[0] == '?')
        {
            prgheading();
            usagelong();
            exit(0);
        }

        /* Resolve the option name. A shorter word is an abbreviation,
         * a longer word is a full name with an attached value. */
        wlen = strlen(word);
        matches = 0;
        match = -1;
        value = NULL;

        for (j = 0; j < (int)(sizeof(opt_table) / sizeof(opt_table[0])); j++)
        {
            nlen = strlen(opt_table[j].name);
            if (wlen <= nlen)
            {
                if (strnicmp(opt_table[j].name, word, wlen) == 0)
                {
                    matches++;
                    match = j;
                    value = NULL;
                }
            }
            else if (opt_table[j].takes_arg &&
                     strnicmp(opt_table[j].name, word, nlen) == 0)
            {
                matches++;
                match = j;
                value = word + nlen;
            }
        }

        if (matches == 0)
        {
            ProgError(MKMSG_GETOPT_ERROR,
                      "MSGPROF: Syntax error unknown option");
        }
        if (matches > 1)
        {
            ProgError(MKMSG_GETOPT_ERROR,
                      "MSGPROF: Ambiguous option");
        }

        /* Fetch the option value if it was not attached */
        if (opt_table[match].takes_arg)
        {
            if (value != NULL && (*value == ':' || *value == '='))
                value++;
            if (value == NULL || *value == '\0')
            {
                if (i + 1 >= argc)
                {
                    ProgError(MKMSG_GETOPT_ERROR,
                              "MSGPROF: No argument for option");
                }
                value = argv[++i];
            }
        }

        switch (opt_table[match].id)
        {
        case OPT_ASM:
            info.src_type = SRC_ASM;
            break;

        case OPT_DOS:
            info.scan_mode |= SCAN_DOS;
            break;

        case OPT_TXT:
            if (msg_set)
            {
                ProgError(MKMSG_GETOPT_ERROR,
                          "MSGPROF: /TXT and /MSG flags incompatible.");
            }
            txt_set = 1;
            info.scan_mode |= SCAN_TXT;
            break;

        case OPT_MSG:
            if (txt_set)
            {
                ProgError(MKMSG_GETOPT_ERROR,
                          "MSGPROF: /TXT and /MSG flags incompatible.");
            }
            msg_set = 1;
            info.scan_mode |= SCAN_MSG;
            break;

        case OPT_REM:
            /* /REM - purpose unknown, ignore */
            break;

        case OPT_DBCS:
            ProgError(MKMSG_GETOPT_ERROR,
                      "MSGPROF: Sorry, DBCS not supported");
            break;

        case OPT_INCLUDE:
            strncpy(info.include, value, sizeof(info.include) - 1);
            break;

        case OPT_MSGDIR:
            strncpy(info.msgdir, value, sizeof(info.msgdir) - 1);
            break;

        case OPT_OUTPUT:
            strncpy(info.outfile, value, sizeof(info.outfile) - 1);
            break;

        case OPT_VERBOSE:
            info.verbose = 1;
            break;

        case OPT_HEADER:
            /* Extract 3-char prefix from header string */
            strncpy(info.header, value, 3);
            info.header[3] = '\0';
            break;

        default:
            ProgError(MKMSG_GETOPT_ERROR,
                      "MSGPROF: Syntax error unknown option");
            break;
        }
    }

    /* An input file name is mandatory */
    if (info.infile[0] == '\0')
    {
        prgheading();
        helpshort();
        exit(MKMSG_NOINPUT_ERROR);
    }

    /* Check input file exists */
    if (access(info.infile, F_OK) != 0)
    {
        ProgError(MKMSG_INPUT_ERROR,
                  "MSGPROF: Input file does not exist.");
    }

    /* Split input file path */
    _splitpath(info.infile, info.indrive, info.indir,
               info.infname, info.inext);

    /* Determine source type if not specified */
    if (info.src_type == 0)
    {
        determine_srctype(&info);
    }

    /* If no scan mode specified, default based on source type */
    if (info.scan_mode == 0)
    {
        if (info.src_type == SRC_ASM)
            info.scan_mode = SCAN_TXT;
        else
            info.scan_mode = SCAN_MSG;
    }

    /* Generate output file name if not provided */
    if (info.outfile[0] == '\0')
    {
        sprintf(info.outfile, "%s.pro", info.infname);
    }

    /* check input == output file */
    if (!strcmp(info.infile, info.outfile))
    {
        ProgError(MKMSG_IN_OUT_COMPARE,
                  "MSGPROF: Input file same as output file");
    }

    /* Setup message file path if not provided */
    if (info.msgfile[0] == '\0')
    {
        /* Try /P parameter first, then MSGDIR env var */
        if (info.msgdir[0] != '\0')
        {
#ifndef UNIX
            sprintf(info.msgfile, "%s\\%s", info.msgdir, DEFAULT_MSGFILE);
#else
            sprintf(info.msgfile, "%s/%s", info.msgdir, DEFAULT_MSGFILE);
#endif
        }
        else
        {
            msgdir_env = getenv("MSGDIR");
            if (msgdir_env)
            {
#ifndef UNIX
                sprintf(info.msgfile, "%s\\%s", msgdir_env, DEFAULT_MSGFILE);
#else
                sprintf(info.msgfile, "%s/%s", msgdir_env, DEFAULT_MSGFILE);
#endif
            }
            else
            {
                strcpy(info.msgfile, DEFAULT_MSGFILE);
            }
        }
    }

    /* Verbose output */
    if (info.verbose)
    {
        printf("MSGPROF Version 1.4\n");
        printf("Creating %s for %s from %s\n",
               info.outfile, info.infile, info.msgfile);
    }

    /* Create identifier mapping list */
    info.identmap = CreateList();

    /* Parse include files to build identifier map */
    rc = parseincludes(&info);
    if (rc != MKMSG_NOERROR)
    {
        DestroyList(&info.identmap, TRUE, &dlrc);
        ProgError(rc, "MSGPROF: Include file parse error");
    }

    /* Create message ID list */
    info.msgids = CreateList();

    /* Scan source file */
    if (info.verbose)
    {
        printf("Scanning source file: '%s'\n", info.infile);
    }

    rc = scansource(&info);
    if (rc != MKMSG_NOERROR)
    {
        DestroyList(&info.msgids, TRUE, &dlrc);
        DestroyList(&info.identmap, TRUE, &dlrc);
        ProgError(rc, "MSGPROF: Source scan error");
    }

    /* Check if source was empty */
    if (GetListSize(info.msgids, &dlrc) == 0)
    {
        if (info.verbose)
        {
            printf("Source file empty\n");
        }
    }

    /* Write control file */
    rc = writecontrol(&info);
    if (rc != MKMSG_NOERROR)
    {
        DestroyList(&info.msgids, TRUE, &dlrc);
        DestroyList(&info.identmap, TRUE, &dlrc);
        ProgError(rc, "MSGPROF: Control file write error");
    }

    if (info.verbose)
    {
        printf("DONE.\n");
    }

    /* Cleanup */
    DestroyList(&info.msgids, TRUE, &dlrc);
    DestroyList(&info.identmap, TRUE, &dlrc);

    return (MKMSG_NOERROR);
}

/* ====================================================================== */
/* Source type determination                                              */
/* ====================================================================== */

/*!
@brief Determine source file type from extension.

Checks the file extension to determine if the source is assembler
or C. Sets the src_type field accordingly.
@param[in,out] info MSGPROF info structure.
@return 0 on success.
*/
int determine_srctype(MSGPROFINFO *info)
{
    if (stricmp(info->inext, ".asm") == 0 ||
        stricmp(info->inext, ".inc") == 0 ||
        stricmp(info->inext, ".s") == 0)
    {
        info->src_type = SRC_ASM;
    }
    else
    {
        info->src_type = SRC_C;
    }
    return (MKMSG_NOERROR);
}

/* ====================================================================== */
/* Include file parsing                                                   */
/* ====================================================================== */

/*!
 * @brief Parse include files to build identifier-to-number mapping.
 *
 * Searches for basemid.inc/h and utilmd*.inc/h files in the /I path,
 * the directory of the source file, the INCLUDE environment variable
 * and the current directory. Builds a mapping of symbolic identifiers
 * to message numbers.
 * @param[in,out] info MSGPROF info structure.
 * @return Error code, 0 on success.
 * @retval MKMSG_NOERROR All reachable include files were processed.
 */
int parseincludes(MSGPROFINFO *info)
{
    char searchpath[_MAX_PATH];
    char filename[_MAX_PATH];
    char dup[1024];
    char *ev;
    char *s;
    char *p;
    size_t len;

    memset(dup, 0, sizeof(dup));

    /* Build search path: /I parameter + source file directory +
     * INCLUDE env + current dir */
    if (info->include[0] != '\0')
    {
        strcat(dup, info->include);
    }

    /* Add the directory of the source file being scanned */
    searchpath[0] = '\0';
    strcat(searchpath, info->indrive);
    strcat(searchpath, info->indir);
    len = strlen(searchpath);
    while (len > 0 &&
           (searchpath[len - 1] == '\\' || searchpath[len - 1] == '/'))
    {
        searchpath[--len] = '\0';
    }
    if (len > 0 && searchpath[len - 1] == ':')
    {
        strcat(searchpath, ".");
    }
    if (searchpath[0] != '\0')
    {
        if (dup[0] != '\0')
        {
#ifndef UNIX
            strcat(dup, ";");
#else
            strcat(dup, ":");
#endif
        }
        strcat(dup, searchpath);
    }

    ev = getenv("INCLUDE");
    if (ev)
    {
        if (dup[0] != '\0')
        {
#ifndef UNIX
            strcat(dup, ";");
#else
            strcat(dup, ":");
#endif
        }
        strcat(dup, ev);
    }

    /* Always search the current directory as well */
    if (dup[0] != '\0')
    {
#ifndef UNIX
        strcat(dup, ";");
#else
        strcat(dup, ":");
#endif
    }
    strcat(dup, ".");

    /* Iterate through path components */
    s = dup;
    do {
#ifndef UNIX
        p = strchr(s, ';');
#else
        p = strchr(s, ':');
#endif
        if (p != NULL)
        {
            *p = '\0';
        }

        /* Copy the path component and strip trailing separators so
         * that a caller supplied path like "C:\dir\" does not produce
         * a doubled separator in the search mask */
        strncpy(searchpath, s, sizeof(searchpath) - 1);
        searchpath[sizeof(searchpath) - 1] = '\0';
        len = strlen(searchpath);
        while (len > 0 &&
               (searchpath[len - 1] == '\\' || searchpath[len - 1] == '/'))
        {
            searchpath[--len] = '\0';
        }
        if (len > 0 && searchpath[len - 1] == ':')
        {
            strcat(searchpath, ".");
        }
        if (searchpath[0] == '\0')
        {
            strcpy(searchpath, ".");
        }

        /* Search for include files based on scan mode */
        if (info->scan_mode & SCAN_TXT)
        {
            /* ASM mode: search for .inc files */
            char searchfiles[2][16];
            int i;

            strcpy(searchfiles[0], "basemid.inc");
            strcpy(searchfiles[1], "utilmd*.inc");

            for (i = 0; i < 2; i++)
            {
                memset(filename, 0, sizeof(filename));
                strcat(filename, searchpath);
#ifndef UNIX
                strcat(filename, "\\");
#else
                strcat(filename, "/");
#endif
                strcat(filename, searchfiles[i]);

#ifndef UNIX
                {
                    struct _finddata_t c_file;
                    int hFile;

                    if ((hFile = _findfirst(filename, &c_file)) != -1)
                    {
                        do {
                            char fullpath[_MAX_PATH];
                            memset(fullpath, 0, sizeof(fullpath));
                            strcat(fullpath, searchpath);
                            strcat(fullpath, "\\");
                            strcat(fullpath, c_file.name);

                            if (info->verbose)
                            {
                                printf("Searching include file: %s\n",
                                       fullpath);
                            }
                            parseincfile(info, fullpath);
                        } while (_findnext(hFile, &c_file) == 0);
                        _findclose(hFile);
                    }
                }
#else
                {
                    DIR *dir;
                    struct dirent *dp;

                    if ((dir = opendir(searchpath)) != NULL)
                    {
                        while ((dp = readdir(dir)) != NULL)
                        {
                            char fullpath[_MAX_PATH];
                            char *ext;

                            memset(fullpath, 0, sizeof(fullpath));
                            strcat(fullpath, searchpath);
                            strcat(fullpath, "/");
                            strcat(fullpath, dp->d_name);

                            ext = strstr(dp->d_name, ".inc");
                            if (((i == 0) &&
                                 !strcmp(searchfiles[i], dp->d_name)) ||
                                ((i == 1) &&
                                 !strncmp(searchfiles[i], dp->d_name, 6) &&
                                 ext > dp->d_name))
                            {
                                if (info->verbose)
                                {
                                    printf("Searching include file: %s\n",
                                           fullpath);
                                }
                                parseincfile(info, fullpath);
                            }
                        }
                        closedir(dir);
                    }
                }
#endif
            }
        }

        if (info->scan_mode & SCAN_MSG)
        {
            /* C mode: search for .h files */
            char searchfiles[2][16];
            int i;

            strcpy(searchfiles[0], "basemid.h");
            strcpy(searchfiles[1], "utilmd*.h");

            for (i = 0; i < 2; i++)
            {
                memset(filename, 0, sizeof(filename));
                strcat(filename, searchpath);
#ifndef UNIX
                strcat(filename, "\\");
#else
                strcat(filename, "/");
#endif
                strcat(filename, searchfiles[i]);

#ifndef UNIX
                {
                    struct _finddata_t c_file;
                    int hFile;

                    if ((hFile = _findfirst(filename, &c_file)) != -1)
                    {
                        do {
                            char fullpath[_MAX_PATH];
                            memset(fullpath, 0, sizeof(fullpath));
                            strcat(fullpath, searchpath);
                            strcat(fullpath, "\\");
                            strcat(fullpath, c_file.name);

                            if (info->verbose)
                            {
                                printf("Searching include file: %s\n",
                                       fullpath);
                            }
                            parsehfile(info, fullpath);
                        } while (_findnext(hFile, &c_file) == 0);
                        _findclose(hFile);
                    }
                }
#else
                {
                    DIR *dir;
                    struct dirent *dp;

                    if ((dir = opendir(searchpath)) != NULL)
                    {
                        while ((dp = readdir(dir)) != NULL)
                        {
                            char fullpath[_MAX_PATH];
                            char *ext;

                            memset(fullpath, 0, sizeof(fullpath));
                            strcat(fullpath, searchpath);
                            strcat(fullpath, "/");
                            strcat(fullpath, dp->d_name);

                            ext = strstr(dp->d_name, ".h");
                            if (((i == 0) &&
                                 !strcmp(searchfiles[i], dp->d_name)) ||
                                ((i == 1) &&
                                 !strncmp(searchfiles[i], dp->d_name, 6) &&
                                 ext > dp->d_name))
                            {
                                if (info->verbose)
                                {
                                    printf("Searching include file: %s\n",
                                           fullpath);
                                }
                                parsehfile(info, fullpath);
                            }
                        }
                        closedir(dir);
                    }
                }
#endif
            }
        }

        if (p != NULL)
        {
            s = p + 1;
        }
    } while (p != NULL);

    return (MKMSG_NOERROR);
}

/*!
@brief Parse an ASM include file (.inc) for identifier definitions.

Reads lines in the format: IDENTIFIER equ NUMBER
and adds them to the identifier mapping list.
@param[in,out] info     MSGPROF info structure.
@param[in]     filename Full path to the .inc file.
@return 0 on success, error code on failure.
*/
int parseincfile(MSGPROFINFO *info, char *filename)
{
    FILE *fpi;
    char *line = NULL;
    unsigned int line_size = 0;
    char id[MAX_IDENT_LEN];
    char equ[4];
    int num;
    unsigned long rc;

    fpi = fopen(filename, "rb");
    if (fpi == NULL)
    {
        return (MKMSG_OPEN_ERROR);
    }

    while (!feof(fpi))
    {
        if (!getline(&line, &line_size, fpi))
            break;
        if (feof(fpi))
            break;

        /* Skip empty lines and comments */
        if (line[0] == ';' || line[0] == '\r' || line[0] == '\n')
            continue;

        memset(id, 0, sizeof(id));
        memset(equ, 0, sizeof(equ));
        num = 0;

        if (3 == sscanf(line, "%80s %3s %d", id, equ, &num))
        {
            if (stricmp(equ, "equ") == 0)
            {
                InsertItem(info->identmap,
                           MAX_IDENT_LEN,
                           id,
                           (TAG)num,
                           NULL,
                           AppendToList,
                           FALSE,
                           &rc);
            }
        }
    }

    if (line)
        free(line);
    fclose(fpi);
    return (MKMSG_NOERROR);
}

/*!
@brief Parse a C header file (.h) for identifier definitions.

Reads lines in the format: #define IDENTIFIER NUMBER
and adds them to the identifier mapping list.
@param[in,out] info     MSGPROF info structure.
@param[in]     filename Full path to the .h file.
@return 0 on success, error code on failure.
*/
int parsehfile(MSGPROFINFO *info, char *filename)
{
    FILE *fpi;
    char *line = NULL;
    unsigned int line_size = 0;
    char define_str[10];
    char id[MAX_IDENT_LEN];
    int num;
    unsigned long rc;

    fpi = fopen(filename, "rb");
    if (fpi == NULL)
    {
        return (MKMSG_OPEN_ERROR);
    }

    while (!feof(fpi))
    {
        if (!getline(&line, &line_size, fpi))
            break;
        if (feof(fpi))
            break;

        /* Skip empty lines and comments */
        if (line[0] == '/' || line[0] == '\r' || line[0] == '\n')
            continue;

        memset(define_str, 0, sizeof(define_str));
        memset(id, 0, sizeof(id));
        num = 0;

        if (3 == sscanf(line, "%9s %80s %d", define_str, id, &num))
        {
            if (stricmp(define_str, "#define") == 0)
            {
                InsertItem(info->identmap,
                           MAX_IDENT_LEN,
                           id,
                           (TAG)num,
                           NULL,
                           AppendToList,
                           FALSE,
                           &rc);
            }
        }
    }

    if (line)
        free(line);
    fclose(fpi);
    return (MKMSG_NOERROR);
}

/* ====================================================================== */
/* Source file scanning                                                   */
/* ====================================================================== */

/*!
@brief Scan the source file for message identifiers.

Dispatches to the appropriate scanning function based on the scan mode.
@param[in,out] info MSGPROF info structure.
@return 0 on success, error code on failure.
*/
int scansource(MSGPROFINFO *info)
{
    FILE *fp;
    int rc = MKMSG_NOERROR;

    fp = fopen(info->infile, "rb");
    if (fp == NULL)
    {
        return (MKMSG_OPEN_ERROR);
    }

    /* Scan for TXT_ identifiers */
    if (info->scan_mode & SCAN_TXT)
    {
        rewind(fp);
        rc = scanforprefix(info, fp, "TXT_");
        if (rc != MKMSG_NOERROR)
        {
            fclose(fp);
            return (rc);
        }
    }

    /* Scan for MSG_ identifiers */
    if (info->scan_mode & SCAN_MSG)
    {
        rewind(fp);
        rc = scanforprefix(info, fp, "MSG_");
        if (rc != MKMSG_NOERROR)
        {
            fclose(fp);
            return (rc);
        }
    }

    /* Scan for DOS API calls */
    if (info->scan_mode & SCAN_DOS)
    {
        rewind(fp);
        rc = scanfordosapi(info, fp);
        if (rc != MKMSG_NOERROR)
        {
            fclose(fp);
            return (rc);
        }
    }

    fclose(fp);
    return (MKMSG_NOERROR);
}

/*!
 * @brief Scan source file for identifiers with a given prefix.
 *
 * Reads the source file line by line and searches for occurrences
 * of the specified prefix. When found, extracts the full identifier
 * and looks up its message number in the mapping list.
 * @param[in,out] info   MSGPROF info structure.
 * @param[in]     fp     File pointer to the source file.
 * @param[in]     prefix Prefix string to search for ("TXT_" or "MSG_").
 * @return Error code, 0 on success.
 * @retval MKMSG_NOERROR The whole file was scanned.
 */
int scanforprefix(MSGPROFINFO *info, FILE *fp, char *prefix)
{
    char *line = NULL;
    unsigned int line_size = 0;
    int prefix_len;

    prefix_len = strlen(prefix);

    while (!feof(fp))
    {
        char *pos;

        if (!getline(&line, &line_size, fp))
            break;
        if (feof(fp))
            break;

        /* Search for all occurrences of prefix in this line */
        pos = line;
        while ((pos = strstr(pos, prefix)) != NULL)
        {
            char ident[MAX_IDENT_LEN];
            int ident_len = 0;
            char *p;
            int msgnum;

            /* Extract identifier characters after prefix */
            memset(ident, 0, sizeof(ident));
            strncpy(ident, pos, prefix_len);
            p = pos + prefix_len;

            while (*p &&
                   (isalnum((unsigned char)*p) || *p == '_') &&
                   ident_len < MAX_IDENT_LEN - prefix_len - 1)
            {
                ident[prefix_len + ident_len] = *p;
                ident_len++;
                p++;
            }
            ident[prefix_len + ident_len] = '\0';

            /* Look up message number */
            msgnum = findmsgnumber(info, ident);
            if (msgnum > 0)
            {
                addmsgid(info, msgnum);
            }

            /* Move past this occurrence */
            pos = p;
        }
    }

    if (line)
        free(line);
    return (MKMSG_NOERROR);
}

/*!
 * @brief Scan source file for DOS API function calls.
 *
 * Reads the source file and searches for DOS API function names
 * from the built-in table. When found, adds associated message numbers.
 * @param[in,out] info MSGPROF info structure.
 * @param[in]     fp   File pointer to the source file.
 * @return Error code, 0 on success.
 * @retval MKMSG_NOERROR The whole file was scanned.
 */
int scanfordosapi(MSGPROFINFO *info, FILE *fp)
{
    char *line = NULL;
    unsigned int line_size = 0;
    int i;

    while (!feof(fp))
    {
        if (!getline(&line, &line_size, fp))
            break;
        if (feof(fp))
            break;

        /* Convert line to uppercase for case-insensitive matching */
        {
            char *p;
            for (p = line; *p; p++)
            {
                *p = toupper((unsigned char)*p);
            }
        }

        /* Check each DOS API function */
        for (i = 0; dos_api_table[i].name[0] != '\0'; i++)
        {
            if (strstr(line, dos_api_table[i].name) != NULL)
            {
                if (dos_api_table[i].msgnum > 0)
                {
                    addmsgid(info, dos_api_table[i].msgnum);
                }
            }
        }
    }

    if (line)
        free(line);
    return (MKMSG_NOERROR);
}

/* ====================================================================== */
/* Identifier lookup                                                      */
/* ====================================================================== */

/*!
 * @brief Find the message number for a given identifier.
 *
 * Searches the identifier mapping list for the specified identifier
 * and returns its associated message number.
 * @param[in,out] info  MSGPROF info structure.
 * @param[in]     ident Identifier string to look up.
 * @return Message number if found.
 * @retval 0 Identifier not found in mapping.
 */
int findmsgnumber(MSGPROFINFO *info, char *ident)
{
    unsigned long listsize;
    unsigned long dlrc;
    unsigned long i;
    TAG itemtag;
    CARDINAL32 itemsize;
    ADDRESS obj;

    listsize = GetListSize(info->identmap, &dlrc);
    if (dlrc != DLIST_SUCCESS)
        return 0;

    GoToStartOfList(info->identmap, &dlrc);

    for (i = 0; i < listsize; i++)
    {
        itemtag = GetTag(info->identmap, NULL, &itemsize, &dlrc);
        if (dlrc == DLIST_SUCCESS)
        {
            obj = GetObject(info->identmap,
                            itemsize,
                            itemtag,
                            NULL,
                            FALSE,
                            &dlrc);
            if (dlrc == DLIST_SUCCESS && obj != NULL)
            {
                if (stricmp((char *)obj, ident) == 0)
                {
                    return (int)itemtag;
                }
            }
        }
        NextItem(info->identmap, &dlrc);
    }

    return 0;
}

/* ====================================================================== */
/* Message ID management                                                  */
/* ====================================================================== */

/*!
@brief Callback parameter structure for duplicate checking.
*/
typedef struct dupcheck_param {
    int msgnum;       /*!< Message number to check */
    int found;        /*!< Flag: 1 if duplicate found */
} DUPCHECK_PARAM;

/*!
@brief Callback function to check for duplicate message numbers.

Used with ForEachItem to check if a message number already exists
in the list.
@param[in]     Object       Item data pointer.
@param[in]     ObjectTag    Item tag (message number).
@param[in]     ObjectSize   Item size in bytes.
@param[in]     ObjectHandle Item handle.
@param[in]     Parameters   Pointer to DUPCHECK_PARAM structure.
@param[in,out] Error        Error code receiver.
*/
void checkdup(ADDRESS Object, TAG ObjectTag,
                             CARDINAL32 ObjectSize, ADDRESS ObjectHandle,
                             ADDRESS Parameters, CARDINAL32 *Error)
{
    DUPCHECK_PARAM *param = (DUPCHECK_PARAM *)Parameters;

    if ((int)ObjectTag == param->msgnum)
    {
        param->found = 1;
        *Error = DLIST_SEARCH_COMPLETE;
    }
}

/*!
 * @brief Add a message number to the output list.
 *
 * Checks for duplicates before adding. Uses the DLIST library
 * with the message number as the tag.
 * @param[in,out] info   MSGPROF info structure.
 * @param[in]     msgnum Message number to add.
 */
void addmsgid(MSGPROFINFO *info, int msgnum)
{
    unsigned long dlrc;
    DUPCHECK_PARAM check;
    char msgid_str[MAX_MSGID_LEN];

    /* Check for duplicate */
    check.msgnum = msgnum;
    check.found = 0;

    ForEachItem(info->msgids,
                checkdup,
                (ADDRESS)&check,
                TRUE,
                &dlrc);

    if (check.found)
        return;

    /* Format message number as 4-digit string */
    sprintf(msgid_str, "%04d", msgnum);

    /* Insert into list with message number as tag */
    InsertItem(info->msgids,
               sizeof(msgid_str),
               msgid_str,
               (TAG)msgnum,
               NULL,
               AppendToList,
               FALSE,
               &dlrc);
}

/* ====================================================================== */
/* Control file output                                                    */
/* ====================================================================== */

/*!
@brief Callback parameter structure for writing message IDs.
*/
typedef struct write_param {
    FILE *fp;         /*!< Output file pointer */
    char header[4];   /*!< Header/prefix for message IDs */
} WRITE_PARAM;

/*!
@brief Callback function to write a message ID line.

Used with ForEachItem to write each message ID to the control file.
@param[in]     Object       Item data pointer.
@param[in]     ObjectTag    Item tag (message number).
@param[in]     ObjectSize   Item size in bytes.
@param[in]     ObjectHandle Item handle.
@param[in]     Parameters   Pointer to WRITE_PARAM structure.
@param[in,out] Error        Error code receiver.
*/
void writeid(ADDRESS Object, TAG ObjectTag,
                            CARDINAL32 ObjectSize, ADDRESS ObjectHandle,
                            ADDRESS Parameters, CARDINAL32 *Error)
{
    WRITE_PARAM *param = (WRITE_PARAM *)Parameters;

    fprintf(param->fp, "%s%04d\r\n", param->header, (int)ObjectTag);
}

/*!
@brief Write the control file (.PRO) output.

Generates the control file in the format expected by MSGEXTRT:
  Line 1: >source_filename
  Line 2: <message_file_path
  Lines 3+: HEADER + 4-digit message number
@param[in,out] info MSGPROF info structure.
@return 0 on success, error code on failure.
*/
int writecontrol(MSGPROFINFO *info)
{
    FILE *fpo;
    WRITE_PARAM wparam;
    unsigned long dlrc;

    fpo = fopen(info->outfile, "wb");
    if (fpo == NULL)
    {
        return (MKMSG_OPEN_ERROR);
    }

    /* Write line 1: source file name */
    fprintf(fpo, ">%s%s\r\n", info->infname, info->inext);

    /* Write line 2: message file path */
    fprintf(fpo, "<%s\r\n", info->msgfile);

    /* Write message IDs */
    wparam.fp = fpo;
    strncpy(wparam.header, info->header, 3);
    wparam.header[3] = '\0';

    ForEachItem(info->msgids,
                writeid,
                (ADDRESS)&wparam,
                TRUE,
                &dlrc);

    fclose(fpo);
    return (MKMSG_NOERROR);
}

/* ====================================================================== */
/* User interface functions                                               */
/* ====================================================================== */

/*!
@brief Print the long usage text (heading + short + long).
*/
void usagelong(void)
{
    helpshort();
    helplong();
}

/*!
 * @brief Print the short usage line.
 */
void helpshort(void)
{
    printf("\nMSGPROF [/ASM] [/DOS] [/TXT | /MSG] [/REM] <inputfile> "
           "[<messagefile>]\n");
    printf("        [/I <include file path>] [/P <msg file directory>]\n");
    printf("        [/O <outputfile>] [/V] [/H <HEADER>]\n");
    printf("        [/DBCS <DBCS range or country>]\n");
}

/*!
 * @brief Print the long usage/help text.
 */
void helplong(void)
{
    printf("\nUse MSGPROF as follows:\n");
    printf("  MSGPROF [/ASM] [/DOS] [/TXT | /MSG] [/REM] <inputfile> "
           "[<messagefile>]\n");
    printf("          [/I <include file path>] [/P <msg file directory>]\n");
    printf("          [/O <outputfile>] [/V] [/H <HEADER>]\n");
    printf("          [/DBCS <DBCS range or country>]\n");
    printf("\nwhere the default values are:\n");
    printf("   path       -  INCLUDE environment variable (=%s)\n",
           getenv("INCLUDE") ? getenv("INCLUDE") : "unassigned");
    printf("   directory  -  MSGDIR environment variable (=%s)\n",
           getenv("MSGDIR") ? getenv("MSGDIR") : "unassigned");
    printf("   outputfile -  <inputfile>.pro in current directory\n");
    printf("   HEADER     -  \"%s0000\"\n", DEFAULT_HEADER);
    printf("   DBCS range -  none\n");
    printf("\nA valid DBCS range is: n10,n11,n20,n21,...,nn0,nn1\n");
    printf("A single number is taken as a DBCS country code.\n");
    printf("\nOptions may be abbreviated uniquely\n");
}

/*!
@brief Print the program heading.
*/
void prgheading(void)
{
    printf("\nOperating System/2 Message Profiler Utility (MSGPROF) "
           "Clone\n");
    printf("Version %s  Yuri Prokushev [yuri.prokushev@gmail.com]\n",
           SYSLVERSION);
    printf("Compiled with Open Watcom %d.%d  %s\n",
           OWMAJOR, OWMINOR, DATE);
}

/*!
@brief Print a standard error message and exit.

If exnum is negative, prints the message and returns.
Otherwise prints the message, shows usage, and exits.
@param[in] exnum   Error number.
@param[in] dispmsg Human-readable error message.
*/
void ProgError(int exnum, char *dispmsg)
{
    char buffer[128];

    sprintf(buffer, "\n%s (%d)\n", dispmsg, exnum);
    if (exnum < 0)
    {
        printf("%s", buffer);
        return;
    }
    else
    {
        helpshort();
        printf("%s", buffer);
        exit(exnum);
    }
}
