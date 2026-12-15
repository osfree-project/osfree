/*!
 * @file
 * @brief HELPMSG command - show help for message or command
 *
 * @copyright (c) osFree Project 2003, 2026, <http://www.osFree.org>
 *            for licence see licence.txt in root directory, or project website
 *
 * @author Yuri Prokushev <yuri.prokushev@gmail.com>
 */

#define INCL_DOS
#define INCL_DOSERRORS
#define INCL_DOSMISC
#define INCL_DOSPROCESS

#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#include "cmd_shared.h"

/*!
 * @def HELPMSG_DEFAULT_MSG
 * @brief Number of the general help message, also used as the syntax screen.
 */
#define HELPMSG_DEFAULT_MSG 1491UL

#if 0
SYS1491P:
o  Alt+Esc to switch to the next session.
o  Ctrl+Esc to switch to the Window List.
o  Select Master Help Index for help about osFree and DOS procedures and tasks.
o  Type HELP message-number for message help.
o  Type HELP [BOOK] SUBJECT to receive online information.
o  Type HELP ON for help text.
o  Type HELP OFF for no help text.
o  Type EXIT to end this osFree session.
#endif

/*!
 * @def HELPMSG_CMDREF_BOOK
 * @brief Book opened by the viewer when the topic is not a message identifier.
 */
#define HELPMSG_CMDREF_BOOK "CMDREF"

/*!
 * @def HELPMSG_DEFAULT_COMSPEC
 * @brief Command interpreter used when COMSPEC is not defined.
 */
#define HELPMSG_DEFAULT_COMSPEC "cmd.exe"

/*!
 * @def HELPMSG_PREFIX_LEN
 * @brief Number of letters in a message identifier prefix, such as "SYS".
 */
#define HELPMSG_PREFIX_LEN 3

/*!
 * @def HELPMSG_FILE_MAX
 * @brief Size of the buffer holding a message file name: "XXX.MSG" and NUL.
 */
#define HELPMSG_FILE_MAX 16

/*!
 * @def HELPMSG_CMDLINE_MAX
 * @brief Maximum length of the command tail passed to the interpreter.
 */
#define HELPMSG_CMDLINE_MAX 256

/*!
 * @def HELPMSG_ARGS_MAX
 * @brief Size of the DosExecPgm argument buffer: program name, tail, two NULs.
 */
#define HELPMSG_ARGS_MAX (CCHMAXPATH + HELPMSG_CMDLINE_MAX)

/*!
 * @def HELPMSG_VIEW_CMD
 * @brief Fixed part of the command tail that starts the documentation viewer.
 */
#define HELPMSG_VIEW_CMD "/C START /F VIEW "

/*!
@def HELPMSG_MAX_DIGITS
@brief Maximum number of digits in a message ID number, see SYS1488I.
*/
#define HELPMSG_MAX_DIGITS 4

/*!
@def HELPMSG_MSG_BAD_CHAR
@brief SYS1487I: an incorrect character was entered in the message ID number.
*/
#define HELPMSG_MSG_BAD_CHAR 1487UL

/*!
@def HELPMSG_MSG_TOO_LONG
@brief SYS1488I: the message ID number contains more than four digits.
*/
#define HELPMSG_MSG_TOO_LONG 1488UL

/*!
@def HELPMSG_MSG_NO_NUMBER
@brief SYS1489I: the message ID number was not entered.
*/
#define HELPMSG_MSG_NO_NUMBER 1489UL

/*!
@def HELPMSG_ID_OK
@brief The argument is a message identifier and the outputs are filled.
*/
#define HELPMSG_ID_OK 0

/*!
@def HELPMSG_ID_NONE
@brief The argument is not a message identifier but a book subject.
*/
#define HELPMSG_ID_NONE 1

/*!
@def HELPMSG_ID_CHAR
@brief The message ID number contains an incorrect character.
*/
#define HELPMSG_ID_CHAR 2

/*!
@def HELPMSG_ID_LONG
@brief The message ID number contains too many digits.
*/
#define HELPMSG_ID_LONG 3

/*!
@def HELPMSG_ID_EMPTY
@brief The message prefix was given without a message ID number.
*/
#define HELPMSG_ID_EMPTY 4

/*!
 * @brief Show the syntax screen of the command and report a syntax error.
 *
 * @return Command return code, always cmd_ERROR_EXIT.
 */
static int helpmsg_syntax(void)
{
    cmd_ShowSystemMessage(HELPMSG_DEFAULT_MSG, 0);

    return cmd_ERROR_EXIT;
}

/*!
 * @brief Start the documentation viewer on a book and a topic.
 *
 * @details The interpreter is started asynchronously with DosExecPgm, so a
 *          failure is reported with the corresponding system message taken
 *          from the message file.
 *
 * @param[in] book  Name of the book to open.
 * @param[in] topic Topic inside the book.
 *
 * @return Command return code.
 * @retval cmd_NO_ERROR   The viewer was started.
 * @retval cmd_ERROR_EXIT The arguments do not fit the buffer or the
 *                        interpreter could not be started.
 */
static int helpmsg_view_book(const char *book, const char *topic)
{
    CHAR args[HELPMSG_ARGS_MAX];
    CHAR obj_name[CCHMAXPATH];
    RESULTCODES codes;
    const char *comspec;
    APIRET rc;
    size_t name_len;
    size_t tail_off;
    size_t need;

    comspec = getenv("COMSPEC");
    if (comspec == NULL || *comspec == '\0')
    {
        comspec = HELPMSG_DEFAULT_COMSPEC;
    }

    name_len = strlen(comspec);
    tail_off = name_len + 1;
    need = tail_off + sizeof(HELPMSG_VIEW_CMD) + strlen(book) + strlen(topic) + 2;
    if (need > sizeof(args) ||
        sizeof(HELPMSG_VIEW_CMD) + strlen(book) + strlen(topic) + 1 > HELPMSG_CMDLINE_MAX)
    {
        return helpmsg_syntax();
    }

    strcpy(args, comspec);
    strcpy(args + tail_off, HELPMSG_VIEW_CMD);
    strcat(args + tail_off, book);
    strcat(args + tail_off, " ");
    strcat(args + tail_off, topic);
    args[need - 1] = '\0';

    rc = DosExecPgm(obj_name, sizeof(obj_name), EXEC_ASYNC, (PSZ)args, NULL,
                    &codes, (PSZ)args);
    if (rc != NO_ERROR)
    {
        cmd_ShowSystemMessage(rc, 0);
        return cmd_ERROR_EXIT;
    }

    return cmd_NO_ERROR;
}

/*!
@brief Split a message identifier into a prefix and a message number.
@details Accepts "SYS1234", "OS21234", "ABC1234" and a bare decimal number.
     The prefix starts with a letter followed by two alphanumeric
     characters; the number consists of decimal digits only and has at
     most HELPMSG_MAX_DIGITS digits. A bare number yields an empty
     prefix, which denotes the system message file. A word not followed
     by a digit is not an identifier and is left to the caller as a book
     subject; only the "SYS" prefix without a number is reported as a
     missing number.
@param[in]  arg     Argument to analyse.
@param[out] prefix  Buffer of HELPMSG_PREFIX_LEN + 1 bytes receiving the
                upper case prefix, or an empty string for a bare number.
@param[out] msg_num Receives the message number when HELPMSG_ID_OK is returned.
@return Classification of the argument.
@retval HELPMSG_ID_OK    Identifier recognised, the outputs are filled.
@retval HELPMSG_ID_NONE  Not an identifier, the argument is a book subject.
@retval HELPMSG_ID_CHAR  The number contains an incorrect character.
@retval HELPMSG_ID_LONG  The number contains too many digits.
@retval HELPMSG_ID_EMPTY The "SYS" prefix was given without a number.
*/
static int helpmsg_parse_id(const char *arg, char *prefix, ULONG *msg_num)
{
    const char *digits;
    char *end;
    unsigned long value;
    size_t len;
    size_t i;

    prefix[0] = '\0';
    len = strlen(arg);
    digits = arg;

    if (len >= HELPMSG_PREFIX_LEN &&
        isalpha((unsigned char)arg[0]) &&
        isalnum((unsigned char)arg[1]) &&
        isalnum((unsigned char)arg[2]))
    {
        for (i = 0; i < HELPMSG_PREFIX_LEN; i++)
        {
            prefix[i] = (char)toupper((unsigned char)arg[i]);
        }
        prefix[HELPMSG_PREFIX_LEN] = '\0';
        digits = arg + HELPMSG_PREFIX_LEN;

        if (*digits == '\0')
        {
            return (strcmp(prefix, "SYS") == 0) ? HELPMSG_ID_EMPTY : HELPMSG_ID_NONE;
        }

        if (!isdigit((unsigned char)*digits))
        {
            return HELPMSG_ID_NONE;
        }
    }
    else if (!isdigit((unsigned char)arg[0]))
    {
        return HELPMSG_ID_NONE;
    }

    for (i = 0; digits[i] != '\0'; i++)
    {
        if (!isdigit((unsigned char)digits[i]))
        {
            return HELPMSG_ID_CHAR;
        }
    }

    if (strlen(digits) > HELPMSG_MAX_DIGITS)
    {
        return HELPMSG_ID_LONG;
    }

    errno = 0;
    value = strtoul(digits, &end, 10);
    if (errno == ERANGE || *end != '\0')
    {
        return HELPMSG_ID_LONG;
    }

    *msg_num = (ULONG)value;
    return HELPMSG_ID_OK;
}

/*!
 * @brief Main entry point of the helpmsg command.
 *
 * @details Without arguments, or with the "/?" switch, the general help
 *          message is shown. A message identifier shows the corresponding
 *          message text. Any other single argument opens the command
 *          reference book at that topic, and two arguments are passed to the
 *          viewer as a book and a topic. All diagnostics are taken from the
 *          message file.
 *
 * @param[in] argc Number of command-line arguments, including the program name.
 * @param[in] argv Command-line arguments: a message identifier, a book name,
 *                 or a book and a topic.
 *
 * @return Command return code.
 * @retval cmd_NO_ERROR   Help was shown or the viewer was started.
 * @retval cmd_ERROR_EXIT The parameters are invalid or the viewer could not
 *                        be started.
 */
int main(int argc, char *argv[])
{
    char prefix[HELPMSG_PREFIX_LEN + 1];
    char msg_file[HELPMSG_FILE_MAX];
    ULONG msg_num;
    int status;

    if (argc == 1 || strcmp(argv[1], "/?") == 0)
    {
        cmd_ShowSystemMessage(HELPMSG_DEFAULT_MSG, 0);
        return cmd_NO_ERROR;
    }

    if (argc > 3)
    {
        return helpmsg_syntax();
    }

    if (argc == 3)
    {
        return helpmsg_view_book(argv[1], argv[2]);
    }

    status = helpmsg_parse_id(argv[1], prefix, &msg_num);
    switch (status)
    {
        case HELPMSG_ID_OK:
            putchar('\n');
            if (prefix[0] == '\0' || strcmp(prefix, "SYS") == 0)
            {
                cmd_ShowSystemMessage(msg_num, 0);
            }
            else
            {
                strcpy(msg_file, prefix);
                strcat(msg_file, ".MSG");
                cmd_ShowMessage((PSZ)msg_file, msg_num, 0);
            }
            return cmd_NO_ERROR;

        case HELPMSG_ID_CHAR:
            cmd_ShowSystemMessage(HELPMSG_MSG_BAD_CHAR, 0);
            return cmd_ERROR_EXIT;

        case HELPMSG_ID_LONG:
            cmd_ShowSystemMessage(HELPMSG_MSG_TOO_LONG, 0);
            return cmd_ERROR_EXIT;

        case HELPMSG_ID_EMPTY:
            cmd_ShowSystemMessage(HELPMSG_MSG_NO_NUMBER, 0);
            return cmd_ERROR_EXIT;

        default:
            break;
    }

    return helpmsg_view_book(HELPMSG_CMDREF_BOOK, argv[1]);
}
