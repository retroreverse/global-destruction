/***************************************************************************
 *                                                                         *
 *   HVSSYS.H                                                              *
 *                                                                         *
 *   The Galacticomm system headers, as the C++ files of the module need   *
 *   them.  Every C++ file includes this header in their place.            *
 *                                                                         *
 *   Three things in the Galacticomm headers need handling before C++      *
 *   will accept them:                                                     *
 *                                                                         *
 *     1. The headers are C, so they sit inside extern "C" and the         *
 *        kernel's functions keep their plain names.                       *
 *     2. struct user in majorbbs.h has a member called "class", which     *
 *        is a C++ keyword.  It is renamed for the length of that one      *
 *        include (never with a global -D, which would break the           *
 *        module's own class definitions).                                 *
 *     3. gcomm.h and majorbbs.h declare catastro(), spr(), shocst(),      *
 *        byenow() and tokopt() with an empty parameter list.  C reads     *
 *        that as "any arguments"; C++ reads it as "none", and a second,   *
 *        correct declaration cannot follow it.  All five are renamed      *
 *        for the length of the includes and declared again with their     *
 *        real parameters.                                                 *
 *                                                                         *
 **************************************************************************/

#ifndef HVSSYS_H
#define HVSSYS_H

#ifdef __cplusplus
extern "C" {

#define catastro catastro_noargs    /* declared catastro() in gcomm.h     */
#define spr spr_noargs              /* declared spr() in gcomm.h          */
#define shocst shocst_noargs        /* declared shocst() in majorbbs.h    */
#define byenow byenow_noargs        /* declared byenow() in majorbbs.h    */
#define tokopt tokopt_noargs        /* declared tokopt() in majorbbs.h    */
#define bgnedt bgnedt_noargs        /* declared bgnedt() in majorbbs.h    */

#include "gcomm.h"

#define class usrcls                /* struct user has a member "class"   */
#include "majorbbs.h"
#undef class

extern BTVFILE *bb;                /* the kernel's current Btrieve file    */

#undef catastro
#undef spr
#undef shocst
#undef byenow
#undef tokopt
#undef bgnedt

void catastro(char *format,...);                  /* fatal error, shut down */
char *spr(char *format,...);                      /* sprintf into a ring  */
void shocst(char *brief,char *format,...);        /* console status line  */
void byenow(int msgnum,...);                      /* say good-bye, hang up */
int tokopt(int msgnum,char *token,...);           /* option among tokens  */
int bgnedt(int size,char *buf,int flags,char *topic,
           int (*whndun)(),int last);             /* the system editor    */

}
#else
#include "gcomm.h"
#include "majorbbs.h"
#endif

#endif
