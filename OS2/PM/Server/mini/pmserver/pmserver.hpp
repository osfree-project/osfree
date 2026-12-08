#define INCL_BASE
#define INCL_PM
#define INCL_GPIERRORS
#define INCL_WINERRORS
#include "F_platform.h"
#include "F_cmd.h"
#include "F_debug.h"
#include "Fs_config.hpp"
#include "Fs_queue.hpp"
#include "Fs_hab.hpp"
#include "Fs_connection.hpp"
#include "Fs_thread.hpp"
#include "Fs_process.hpp"
#include "Fs_wnd.hpp"
#include "Fs_server.hpp"
#define GPI_SERVER
#include "gpi_ps.h"          /* pulls in goca_parser.hpp + F_goca.h */
#include "goca_emit.h"       /* GocaEmit* order emitters */

//#define INCL_GREALL
//#include "pmddi.h"
