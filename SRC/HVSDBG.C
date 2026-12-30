/***************************************************************************
 *                                                                         *
 *   HVSDBG.C                                                              *
 *                                                                         *
 *   The module's link to the debugging add-on, HVSDEBUG.DLL.  The module  *
 *   calls the add-on through function pointers, which start out at a loader.*
 *   The first call of any of them runs it: all pointers are set to an empty*
 *   function, and if HVSDEBUG.DLL can be loaded they are set to its       *
 *   routines.  Without the add-on the debug calls do nothing.             *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "phapi.h"

typedef void (*hvsdbgfn)();

static void load_debug_add_on(void);

static HMODULE hvsdbg_mod=0;                 /* handle of HVSDEBUG.DLL     */

hvsdbgfn debug_set_output=load_debug_add_on;
static hvsdbgfn debug_force_reset=load_debug_add_on;
hvsdbgfn debug_log=load_debug_add_on;
static hvsdbgfn debug_draw=load_debug_add_on;

/*
The empty default: what the four pointers point at when HVSDEBUG.DLL is not
there, so that calling them does nothing.
*/
static void
debug_do_nothing(void)
{
}

/*
Points the four debug pointers at the empty function, then tries to load
HVSDEBUG.DLL.  If it loads, the four routines the add-on exports are looked
up by name and their addresses replace the empty function in the pointers
(+0x000A _DebugLog, +0x0002 _DebugSetOutput, +0x0006 _DebugForceReset,
+0x000E _DebugDraw).  The pointers are set before the load, so a failed
load leaves them harmless.
*/
static void
load_debug_add_on(void)
{
     char fail[20];                /* the system's name of a failed part   */
     int rc;                       /* result of the load                   */

     debug_set_output=debug_do_nothing;
     debug_force_reset=debug_do_nothing;
     debug_log=debug_do_nothing;
     debug_draw=debug_do_nothing;
     rc=DosLoadModule((PSZ)fail,sizeof(fail),"HVSDEBUG.DLL",&hvsdbg_mod);
     if (rc == 0) {
          DosGetProcAddr(hvsdbg_mod,"_DebugLog",(PPFN)&debug_log);
          DosGetProcAddr(hvsdbg_mod,"_DebugSetOutput",(PPFN)&debug_set_output);
          DosGetProcAddr(hvsdbg_mod,"_DebugForceReset",
                         (PPFN)&debug_force_reset);
          DosGetProcAddr(hvsdbg_mod,"_DebugDraw",(PPFN)&debug_draw);
     }
}
