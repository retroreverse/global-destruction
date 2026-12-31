/***************************************************************************
 *                                                                         *
 *   HVSLIB.H                                                              *
 *                                                                         *
 *   The classes and routines the files of HVSGD.DLL share: the Btrieve    *
 *   and message-file classes, the application class, and the              *
 *   "HyperSpace" coroutines that let a user's session wait for input.     *
 *                                                                         *
 **************************************************************************/

#ifndef HVSLIB_H
#define HVSLIB_H

#include "hvssys.h"

/*--- HVSDBG.C: the debugging add-on (does nothing without its DLL) ------*/

typedef void (*hvsdbgfn)(...);

extern "C" {
extern hvsdbgfn debug_set_output;
extern hvsdbgfn debug_log;
}

/*--- BTFILE.CPP: a Btrieve file -----------------------------------------*/

class btfile {
public:
     /* +0x00 the record buffer of the open file (bb->data) */
     char *data;
     /* +0x04 1 when this object opened the file itself */
     int owns;
     BTVFILE *bb;                            /* +0x06 the Btrieve file */
     /* +0x0A not used by any routine */
     int spare;

     btfile();                               /* empty object */
     btfile(char *name,int reclen);          /* open a file by name */
     btfile(BTVFILE *b);                     /* use an open file */
     void reset();                           /* forget the file */
     void open(char *name,int reclen);       /* open and own */
     void attach(BTVFILE *b);                /* use, do not own */
     void close();                           /* close if owned */
     ~btfile();                             
     void set();                             /* setbtv(bb) */
     void update(void *rec);                 /* updbtv */
     void updatev(void *rec,int length);     /* upvbtv */
     void insert(void *rec);                 /* insbtv */
     void insertv(void *rec,int length);     /* invbtv */
     void remove();                          /* delbtv */
     void openmode(int mode);                /* omdbtv (no setbtv) */
     int length();                           /* llnbtv */
     /* obtbtv, option 5 */
     int get_eq(void *rec,void *key,int keynum);
     /* obtbtv, option 9 */
     int get_ge(void *rec,void *key,int keynum);
     int step_next();                        /* qnpbtv(56) */
     int step_prev();                        /* qnpbtv(57) */
     /* gabbtv(absbtv()) */
     void get_current(void *rec,int keynum);
     long count();                           /* cntrbtv */
     long position();                        /* absbtv */
     /* gabbtv */
     void get_abs(void *rec,long pos,int keynum);
     /* aabbtv */
     int acq_abs(void *rec,long pos,int keynum);
     int query_lo(int keynum);               /* qrybtv option 62 */
     int query_hi(int keynum);               /* qrybtv option 63 */
     int query_eq(void *key,int keynum);     /* qrybtv option 55 */
     int query_ge(void *key,int keynum);     /* qrybtv option 59 */
};

/*--- MSGFILE.CPP: a message file ----------------------------------------*/

class msgfile {
public:
     /* +0x00 the open message file (opnmsg) */
#ifdef GCWINNT
     HMCVFILE mb;
#else
     FILE *mb;
#endif
     /* +0x04 not 0: call setmbk(mb) before each use */
     int usembk;

     msgfile();                              /* new(6), reset(1) */
     void init(unsigned maxsiz);             /* inimsg */
     void open(char *mcvfil);                /* close, then opnmsg */
     /* no file, set the flag */
     void reset(int usembk);
     void reset(char *mcvfil,int usembk);    /* flag, then open */
     void close();                           /* clsmsg */
     ~msgfile();                            
     /* text to the output buffer */
     void prf(int msgnum,...);
     void pmlt(int msgnum,...);              /* text to pmlt */
     /* one of several numbered texts */
     void prfrnd(int msgnum,...);
     /* format to the output buffer */
     void prfstr(char *format,...);
     void pmltstr(char *format,...);         /* format to pmlt */
     /* one character to the buffer */
     void prfchr(char c);
     /* send the output buffer */
     void flush(int unum) { outprf(unum); }
    
     int numopt(int msgnum,int floor,int ceiling);
    
     long lngopt(int msgnum,long floor,long ceiling);
    
     unsigned hexopt(int msgnum,unsigned floor,unsigned ceiling);
     int ynopt(int msgnum);                 
     int chropt(int msgnum);                
     char *stgopt(int msgnum);              
     /* key named by an option */
     int hasmkey(int msgnum);
     /* (does not use the file) */
     int haskey(char *lock);
     char *getmsg(int msgnum);              
     char *rawmsg(int msgnum);              
     /* make this file current */
     void setmbk();
};

/*--- MAPP.CPP: the application class ------------------------------------*/

class MApplication {
public:
     int modnum;                             /* number of the module       */

     MApplication(char *mdffil);
     virtual ~MApplication();
     virtual void Logon();                   /* supplemental logon         */
     virtual void Main();                    /* the user picked the module */
     virtual void Logoff();                  /* supplemental logoff        */
     virtual void Status();                  /* a status nobody handled    */
     virtual int Inject();                   /* another user's text        */
     virtual void Hangup();                  /* the line was dropped       */
     virtual void Cleanup();                 /* nightly clean-up           */
     virtual void DeleteUser(char *uid);     /* an account was deleted     */
     virtual void Start();                   /* once, after the start-up   */
     virtual void Backbone();                /* the background thread      */
     void Register();                        /* register_module()          */
};

extern "C" struct module ThisModule;

void Trim(char *str);
int WaitOutput(int unused);
int AskUserId(char *uid,msgfile *file,int prompt,int help);
int WaitRecord(btfile *file,int keynum);

/* what HYPER runs on the user's own stack                                 */
void AppLogon(void);
void AppLogoff(void);
void AppMain(void);
void AppBackbone(void);

/*--- HYPER.CPP: the sessions --------------------------------------------*/

void HyperInit(void);
void ExitModule(void);
void LineInput(void);
void Sleep(int ticks);
void HyperKill(int chan);
#ifdef GCWINNT
extern "C" GBOOL HSLineInput(void);
#else
extern "C" int HSLineInput(void);
#endif
void HSStatus(void);
void NextCommand(void);
void CharOn(void);
void CharOff(void);
char GetChar(int wait);
int TimeSlice(unsigned long limit);
void HyperForever(void);
void HyperBackbone(unsigned stack,int delay);

#endif
