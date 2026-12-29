#define INCL_BASE
#define INCL_PM
#define INCL_GPIERRORS
#define INCL_WINERRORS
#define INCL_WINWINDOWMGR 
#define INCL_WINMESSAGEMGR
#define INCL_WINMENUS
#include "F_platform.h"
#include "F_atom.h"
#include "F_cmd.h"
#include "Fs_config.hpp"
#include "F_debug.h"
#include "Fs_queue.hpp"
#include "Fs_hab.hpp"
#include "Fs_connection.hpp"
#include "Fs_thread.hpp"
#include "Fs_process.hpp"
#include "Fs_wnd.hpp"
#include "Fs_wnd_frame.hpp"
#include "Fs_wnd_menu.hpp"
#include "Fs_class.hpp"
#include "Fs_server.hpp"
#define GPI_SERVER
#include "gpi_ps.h"          /* pulls in goca_parser.hpp + F_goca.h */
#include "goca_emit.h"       /* GocaEmit* order emitters */

#include "F_pmtype.h"

/*!
 * @def DBG_TAG
 * @brief Debug subsystem tag used by F_DbgPrint in this module.
 */
#define DBG_TAG     "PMSERVER"

/*!
 * @def DBG_SECTION
 * @brief Debug subsystem tag used by F_DbgPrint in this module.
 */
#define DBG_SECTION F_DBG_SEC_PMSERVER
