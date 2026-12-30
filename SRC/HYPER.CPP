/***************************************************************************
 *                                                                         *
 *   HYPER.CPP                                                             *
 *                                                                         *
 *   "HyperSpace": every user's session runs as a coroutine on a stack     *
 *   segment of its own, so that a routine deep inside the game can wait   *
 *   for the next line of input.  The kernel's input and status routines   *
 *   start or resume the session of the line; the session goes back to     *
 *   them with longjmp().  One more coroutine runs in the background.      *
 *                                                                         *
 **************************************************************************/

#include "hvslib.h"
#include <setjmp.h>
#include <dos.h>
extern "C" {
#include <phapi.h>
}

#define FILLER    ((char)0xA5)     /* what an unused stack is filled with  */

struct session {                   /* the session of one line              */
     char *stack;                  /*   its stack segment, or NULL         */
     jmp_buf jb;                   /*   where it goes on                   */
};

static int MaxStack=0;             /* most stack any session has used      */
static int MinStack=32767;         /* least stack any session has used     */
static int StackSize=0;            /* size of a session's stack            */
static struct session *Sessions=NULL;   /* one for every line              */
static int Waiting=0;              /* the session waits for input          */
static int *CharWait=NULL;         /* per line: waits for one character    */
static int *pActdet=NULL;          /* the kernel's activity flag           */
static jmp_buf MainJump={{0}};     /* back to the kernel's stack           */
static int Inside=0;               /* a session is running                 */
static unsigned long SliceStart=0; /* when it was started or resumed       */
static int Foreground=1;           /* cleared in the background thread     */
static int BackNew=0;              /* the background thread is to start    */
static int BackStackSize=0;        /*   size of its stack                  */
static char *BackStack=NULL;       /*   its stack segment                  */
static jmp_buf BackReturn={{0}};   /* from the background thread back      */
static jmp_buf BackJump={{0}};     /* where the background thread goes on  */

static char *AllocSegment(unsigned size);
static void FreeSegment(char *seg);
static void BackgroundTick(void);

extern "C" void hsjump(char *newsp,void (*rouptr)(void));  /* HSJUMP.ASM   */

/* the exported name of this object (nobody calls it)                      */
extern "C" void EXPORT
hc_hyper(void)
{
}

/* Finds the kernel's activity flag (older kernels do not have it).        */
static void
FindActdet(void)
{
     HMODULE mod;
     int err;

     err=DosGetModHandle("MAJORBBS",&mod);
     if (err == 0) {
          err=DosGetProcAddr(mod,"_ACTDET",(PPFN)&pActdet);
          if (err != 0) {
               pActdet=NULL;
          }
     }
}

void
HyperInit(void)
{
     Sessions=(struct session *)alczer(nterms*sizeof(struct session));
     CharWait=(int *)alczer(nterms*sizeof(int));
     FindActdet();
}

/* Ends the session: the kernel gets the line back.                        */
void
ExitModule(void)
{
     if (status != CRSTG
      && !((usrptr->usrcls == SUPLON || usrptr->usrcls == SUPLOF)
           && status == 192)) {
          btuinj(usrnum,CRSTG);
          do {
               LineInput();
          } while (status != CRSTG);
     }
     Waiting=0;
     longjmp(MainJump,1);
}

/* Lets the session wait until the kernel has a line of input for it.      */
void
LineInput(void)
{
     if (!Foreground) {
          catastro("HS: UNABLE TO GET LINE INPUT IN BACKGROUND THREAD!");
     }
     if (setjmp(Sessions[usrnum].jb) == 0) {
          Waiting=1;
          longjmp(MainJump,1);
     }
}

/* Lets the others run for a while.                                        */
void
Sleep(int ticks)
{
     if (Foreground) {
          btuinj(usrnum,CYCLE);
          LineInput();
     }
     else {
          if (ticks == 0) {
               ticks=1;
          }
          if (setjmp(BackJump) == 0) {
               rtkick(ticks,BackgroundTick);
               longjmp(BackReturn,1);
          }
     }
}

/* Frees the stack of a line's session and notes how much of it was used.  */
void
HyperKill(int chan)
{
     int unused=0;
     int used;
     char *stack;

     stack=Sessions[chan].stack;
     if (stack != NULL) {
          while (unused < StackSize && stack[unused] == FILLER) {
               unused++;
          }
          used=StackSize-unused;
          if (used > MaxStack) {
               MaxStack=used;
          }
          if (used < MinStack) {
               MinStack=used;
          }
          FreeSegment(stack);
          Sessions[chan].stack=NULL;
     }
}

/* Makes a copy of a segment.                                              */
static char *
CloneSegment(SEL sel)
{
     char *copy;
     unsigned size;
     DESC desc;
     int err;

     err=DosGetSegDesc(sel,&desc);
     if (err != 0) {
          catastro("DosGetSegDesc error: %u",err);
          return(NULL);
     }
     size=(unsigned)desc.size;
     copy=AllocSegment((unsigned)desc.size);
     StackSize=size;
     memcpy(copy,MK_FP(sel,0),size);
     return(copy);
}

/* Gives a line's session a stack: a copy of the kernel's.                 */
static void
MakeStack(int chan)
{
     if (Sessions[chan].stack != NULL) {
          catastro("HS STACK RECURSION ERROR");
     }
     Sessions[chan].stack=CloneSegment(_SS);
}

/* The module's input routine: starts the session of the line, or goes on
   with it.                                                                */
extern "C" int
HSLineInput(void)
{
     void (*rouptr)(void);

     if (Inside) {
          debug_log("*** Attempted status-3 HyperSpace re-entry! UserID: %s",
                    usaptr->userid);
          return(1);
     }
     Inside=1;
     if (setjmp(MainJump) == 0) {
          rstrin();
          disable();
          SliceStart=btuhrt;
          enable();
          if (Sessions[usrnum].stack == NULL) {
               MakeStack(usrnum);
               switch (usrptr->usrcls) {
               case SUPLON:
                    rouptr=AppLogon;
                    break;
               case SUPLOF:
                    rouptr=AppLogoff;
                    break;
               case ACTUSR:
                    rouptr=AppMain;
                    break;
               default:
                    catastro("UNKNOWN CLASS: %u",usrptr->usrcls);
               }
               CharWait[usrnum]=0;
               hsjump(Sessions[usrnum].stack+StackSize,rouptr);
          }
          else {
               if (usrptr->flags&ABOIP) {
                    btuclo(usrnum);
                    input[0]='\0';
                    margc=0;
                    margv[0]=nxtcmd=input;
               }
               longjmp(Sessions[usrnum].jb,1);
          }
     }
     if (prfptr != prfbuf) {
          outprf(usrnum);
     }
     if (!Waiting) {
          HyperKill(usrnum);
     }
     Inside=0;
     return(Waiting);
}

/* The module's status routine for CYCLE: goes on with a session that
   sleeps.  One that waits for a character goes on sleeping until there is
   one.                                                                    */
void
HSStatus(void)
{
     if (Inside) {
          debug_log("*** Attempted status-%d HyperSpace re-entry! UserID: %s",
                    status,usaptr->userid);
          return;
     }
     Inside=1;
     if (CharWait[usrnum] && status == CYCLE && btuibw(usrnum) == 0) {
          if (pActdet != NULL && btuibw(usrnum) == 0) {
               *pActdet=0;
          }
          btuinj(usrnum,CYCLE);
     }
     else {
          if (setjmp(MainJump) == 0) {
               disable();
               SliceStart=btuhrt;
               enable();
               if (Sessions[usrnum].stack != NULL) {
                    longjmp(Sessions[usrnum].jb,1);
               }
          }
          if (prfptr != prfbuf) {
               outprf(usrnum);
          }
     }
     Inside=0;
}

static char *
AllocSegment(unsigned size)
{
     SEL sel;
     int err;

     err=DosAllocSeg(size,&sel,0);
     if (err != 0) {
          catastro("DOSALLOCSEG ERROR %u!",err);
     }
     return((char *)MK_FP(sel,0));
}

static void
FreeSegment(char *seg)
{
     int err;

     err=DosFreeSeg(FP_SEG(seg));
     if (err != 0) {
          catastro("DOSFREESEG ERROR %u!",err);
     }
}

/* Goes on with the next command of the line, or waits for a new line.     */
void
NextCommand(void)
{
     if (endcnc()) {
          outprf(usrnum);
          LineInput();
     }
     bgncnc();
}

/* The user's keys are read one by one from now on.                        */
void
CharOn(void)
{
     btutrg(usrnum,outbsz);
     btuech(usrnum,0);
}

/* The user's input is read by the line again.                             */
void
CharOff(void)
{
     btutrg(usrnum,0);
     echonu(usrnum);
}

/* Reads one key; without wait 0 is returned when none was pressed.        */
char
GetChar(int wait)
{
     char c;

     if (!wait && btuibw(usrnum) < 0) {
          return(0);
     }
     while (1) {
          if (btuibw(usrnum) > 0) {
               btutrg(usrnum,1);
               btuict(usrnum,&c);
               btutrg(usrnum,outbsz);
               return(c);
          }
          CharWait[usrnum]=1;
          Sleep(0);
          CharWait[usrnum]=0;
     }
}

/* Has the session been running for longer than limit?                     */
int
TimeSlice(unsigned long limit)
{
     unsigned long now;

     disable();
     now=btuhrt;
     enable();
     return(now-SliceStart > limit);
}

/* Ends the background thread.                                             */
void
HyperForever(void)
{
     longjmp(BackReturn,2);
}

/* Runs the background thread until it sleeps or ends.                     */
static void
BackgroundTick(void)
{
     int back;

     setjmp(BackReturn);
     back=setjmp(BackReturn);
     Foreground=0;
     if (back == 0) {
          disable();
          SliceStart=btuhrt;
          enable();
          if (BackNew) {
               BackNew=0;
               hsjump(BackStack+BackStackSize,AppBackbone);
          }
          else {
               longjmp(BackJump,1);
          }
          if (back == 2) {
               FreeSegment(BackStack);
          }
     }
     Foreground=1;
}

/* Starts the background thread after delay seconds.                       */
void
HyperBackbone(unsigned stack,int delay)
{
     if (delay == 0) {
          delay=1;
     }
     BackNew=1;
     BackStackSize=stack;
     BackStack=AllocSegment(stack);
     rtkick(delay,BackgroundTick);
}
