/***************************************************************************
 *                                                                         *
 *   MAPP.CPP                                                              *
 *                                                                         *
 *   The application class of the module developer's library.  The kernel   *
 *   calls plain C routines; the ones in this file pass each call on to    *
 *   the one application object (pApp) of the module.  Also here: a few    *
 *   string and input routines.                                            *
 *                                                                         *
 **************************************************************************/

#include "hvslib.h"

static void AppStart(void);
static void AppStatus(void);
#ifdef GCWINNT
static GBOOL AppInject(void);
#else
static int AppInject(void);
#endif
static void AppHangup(void);
static void AppCleanup(void);
static void AppDelete(char *uid);
static void AppFinish(void);

extern "C" {

struct module ThisModule={
     "*",
#ifdef GCWINNT
     (GBOOL (*)(VOID))exit,
     (GBOOL (*)(VOID))exit,
#else
     (int (*)())exit,
     (int (*)())exit,
#endif
     AppStatus,
     AppInject,
     HSLineInput,
     AppHangup,
     AppCleanup,
#ifdef GCWINNT
     AppDelete,
#else
     (void (*)())AppDelete,
#endif
     AppFinish
};

}

static MApplication *pApp=NULL;              /* the application            */

/* the exported name of this object (nobody calls it)                      */
extern "C" void EXPORT
hc_mapp(void)
{
}

static void
AppStart(void)
{
     pApp->Start();
}

void
AppMain(void)
{
     bgncnc();
     cncchr();
     pApp->Main();
     ExitModule();
}

void
AppLogon(void)
{
     pApp->Logon();
     ExitModule();
}

void
AppLogoff(void)
{
     pApp->Logoff();
     ExitModule();
}

static void
AppStatus(void)
{
     if (status == CYCLE) {
          HSStatus();
     }
     else {
          pApp->Status();
     }
}

#ifdef GCWINNT
static GBOOL
AppInject(void)
{
     return((GBOOL)pApp->Inject());
}
#else
static int
AppInject(void)
{
     return(pApp->Inject());
}
#endif

static void
AppHangup(void)
{
     pApp->Hangup();
     HyperKill(usrnum);
}

static void
AppCleanup(void)
{
     pApp->Cleanup();
}

static void
AppDelete(char *uid)
{
     pApp->DeleteUser(uid);
}

static void
AppFinish(void)
{
     delete pApp;
}

MApplication::MApplication(char *mdffil)
{
     debug_set_output(1);
     HyperInit();
     stzcpy(ThisModule.descrp,gmdnam(mdffil),MNMSIZ);
     pApp=this;
     rtkick(1,AppStart);
}

MApplication::~MApplication()
{
}

void
MApplication::Register()
{
     modnum=register_module(&ThisModule);
}

void
MApplication::Start()
{
}

void
MApplication::Logon()
{
}

void
MApplication::Main()
{
}

void
MApplication::Logoff()
{
}

void
MApplication::Status()
{
     dfsthn();
}

int
MApplication::Inject()
{
     btuxmn(othusn,prfbuf);
     btuoes(othusn,1);
#ifdef GCWINNT
     usroff(othusn)->flags|=INJOIP;
#else
     user[othusn].flags|=INJOIP;
#endif
     return(1);
}

void
MApplication::Hangup()
{
}

void
MApplication::Cleanup()
{
}

void
MApplication::DeleteUser(char *)
{
}

void
MApplication::Backbone()
{
}

/* Waits until the user's output has gone out; 1 if it was aborted.        */
int
WaitOutput(int)
{
     int aborted=0;

     while (btuoba(usrnum) < outbsz-1) {
          Sleep(0);
          if (usrptr->flags&ABOIP) {
               aborted=1;
               break;
          }
     }
     return(aborted);
}

static void
TrimRight(char *str)
{
     char *cp;

     cp=strchr(str,'\0')-1;
     while (cp >= str) {
          if (*cp != ' ') {
               break;
          }
          *cp='\0';
          cp--;
     }
}

static void
TrimLeft(char *str)
{
     char *cp;

     cp=str;
     while (*cp == ' ') {
          cp++;
     }
     if (str != cp) {
          strcpy(str,cp);
     }
}

/* Removes the spaces at both ends of a string.                            */
void
Trim(char *str)
{
     TrimRight(str);
     TrimLeft(str);
}

/* Asks for a User-ID with the text prompt and copies it to uid; "?" shows
   the text help, "X" goes back (1 is returned).                           */
int
AskUserId(char *uid,msgfile *file,int prompt,int help)
{
     int found;

     strcpy(uid,"<No user-id>");
     clrxrf();
     while (1) {
          file->prf(prompt);
again:
          LineInput();
          parsin();
          if (sameas(input,"")) {
               continue;
          }
          if (sameas(input,"?")) {
               file->prf(help);
               continue;
          }
          if (sameas(input,"X")) {
               clrxrf();
               prompt=1;
               break;
          }
          found=hdluid(input);
          if (found == -2) {
               goto again;
          }
          if (found == -1) {
               continue;
          }
          prompt=0;
          strcpy(uid,uidxrf.userid);
          break;
     }
     return(prompt);
}

/* Lets the user's output run low, then goes back to the current record of
   the file; 1 if the user typed something.                                */
int
WaitRecord(btfile *file,int keynum)
{
     long pos;

     pos=file->position();
     Sleep(0);
     if (status == CRSTG) {
          LineInput();
          return(1);
     }
     while (btuoba(usrnum) < 2048) {
          Sleep(0);
          if (status == CRSTG) {
               LineInput();
               return(1);
          }
     }
     file->get_abs(NULL,pos,keynum);
     return(0);
}

/* the background thread                                                   */
void
AppBackbone(void)
{
     pApp->Backbone();
     HyperForever();
}
