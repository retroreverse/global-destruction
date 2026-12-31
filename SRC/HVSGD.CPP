/***************************************************************************
 *                                                                         *
 *   HVSGD.CPP                                                             *
 *                                                                         *
 *   Global Destruction 1.02: the game.  Two to sixteen players at a       *
 *   table each lead a country, and take turns to play cards: missiles,    *
 *   warheads, defenses, spies, propaganda.  Whoever has population left   *
 *   at the end wins.                                                      *
 *                                                                         *
 **************************************************************************/

#include "gd.h"

struct command {                   /* a command                            */
     char *name;                   /*   what the player types              */
     int arg;                      /*   passed on to the routine           */
     int (*rouptr)(char *text,int arg);
                                   /*   1 if it did something              */
};

struct help {                      /* a help topic                         */
     char *name;                   /*   what the player types after HELP   */
     int msgnum;                   /*   its message                        */
};

struct secret {                    /* something a Special card can do      */
     void (*rouptr)(unsigned who);
     int weight;                   /*   how likely it is                   */
     int target;                   /*   it hits a player of your choice    */
};

/*--- the cards ----------------------------------------------------------*/

static int PlayBomber(int card);
static int PlayDefense(int card);
static int PlayImmigration(int card);
static int PlayMirv(int card);
static int PlayMissile(int card);
static int PlayPropaganda(int card);
static int PlaySpecial(int card);
static int PlaySpy(int card);
static int PlayWarhead(int card);

/* name, help, type, how many, level, dice, spare, flags, routine, texts   */
struct card cards[]={
     {"Error card",       0,        0,          0, 0,  0,  0,0,
      NULL,0},
     {"Aegis VI",         CHABM,    ABM,        8, 6,  0,  0,0,
      PlayDefense,0},
     {"Nexus V",          CHABM,    ABM,       12, 5,  0,  0,0,
      PlayDefense,0},
     {"Avatar IV",        CHABM,    ABM,       18, 4,  0,  0,0,
      PlayDefense,0},
     {"Patriot III",      CHABM,    ABM,       25, 3,  0,  0,0,
      PlayDefense,0},
     {"Guardian II",      CHABM,    ABM,       28, 2,  0,  0,0,
      PlayDefense,0},
     {"Liberator I",      CHABM,    ABM,       30, 1,  0,  0,0,
      PlayDefense,0},
     {"Thunderbolt VI",   CHMISS,   MISSILE,   12, 6,  0,  0,0,
      PlayMissile,0},
     {"Hellbore V",       CHMISS,   MISSILE,   18, 5,  0,  0,0,
      PlayMissile,0},
     {"Ares IV",          CHMISS,   MISSILE,   24, 4,  0,  0,0,
      PlayMissile,0},
     {"Trident III",      CHMISS,   MISSILE,   38, 3,  0,  0,0,
      PlayMissile,0},
     {"Viper II",         CHMISS,   MISSILE,   42, 2,  0,  0,0,
      PlayMissile,0},
     {"MIRV Component I", CHMISS,   MISSILE,    0, 1,  0,  0,NOTDEALT,
      PlayMissile,0},
     {"150 mt VI",        CHWAR,    WARHEAD,   10, 6, 30,  0,0,
      PlayWarhead,0},
     {"100 mt V",         CHWAR,    WARHEAD,   15, 5, 20,  0,0,
      PlayWarhead,0},
     {"70 mt IV",         CHWAR,    WARHEAD,   20, 4, 14,  0,0,
      PlayWarhead,0},
     {"40 mt III",        CHWAR,    WARHEAD,   30, 3,  8,  0,0,
      PlayWarhead,0},
     {"20 mt II",         CHWAR,    WARHEAD,   35, 2,  4,  0,0,
      PlayWarhead,0},
     {"10 mt I",          CHWAR,    WARHEAD,   95, 1,  2,  0,0,
      PlayWarhead,0},
     {"Brainwashing",     CHPERS,   PROPAGAND, 12, 3, 10, 50,0,
      PlayPropaganda,PERSM3},
     {"Persuasion",       CHPERS,   PROPAGAND, 18, 2,  5, 30,0,
      PlayPropaganda,PERSM2},
     {"Misinformation",   CHPERS,   PROPAGAND, 24, 1,  2, 10,0,
      PlayPropaganda,PERSM1},
     {"Super Immigration",CHPOP,    MIGRATION,  6, 2,  5,  0,0,
      PlayImmigration,POPM1},
     {"Immigration",      CHPOP,    MIGRATION, 12, 1,  2,  0,0,
      PlayImmigration,POPM1},
     {"Jet Fighter",      CHJET,    JET,       12, 0,  0,  0,0,
      PlayDefense,0},
     {"Bomber",           CHBOMBR,  BOMBER,    12, 0,  0,  0,0,
      PlayBomber,0},
     {"Special",          CHSECRET, SPECIAL,   15, 0,  0,  0,0,
      PlaySpecial,0},
     {"Counterspy",       CHCSPY,   COUNTERSP, 32, 0,  0,  0,0,
      PlayDefense,0},
     {"Spy",              CHSPY,    SPY,       32, 0,  0,  0,0,
      PlaySpy,0},
     {"MIRV Missile",     CHMIRV,   MIRV,      16, 0,  0,  0,0,
      PlayMirv,0}
};
unsigned ncards=sizeof(cards)/sizeof(cards[0]);

char **countries=NULL;                       /* names of the countries     */
static char **actions=NULL;                  /* the action words           */
static unsigned *actcounts=NULL;             /* texts for each of them     */
static unsigned nactions=0;                  /* number of action words     */

/*--- the commands and the help topics -----------------------------------*/

static int CmdActions(char *text,int arg);
static int CmdCountry(char *text,int arg);
static int CmdDefend(char *text,int arg);
static int CmdDefense(char *text,int arg);
static int CmdErase(char *text,int arg);
static int CmdExit(char *text,int arg);
static int CmdIncoming(char *text,int arg);
static int CmdJoin(char *text,int arg);
static int CmdMake(char *text,int arg);
static int CmdNuke(char *text,int arg);
static int CmdPass(char *text,int arg);
static int CmdPick(char *text,int arg);
static int CmdPlay(char *text,int arg);
static int CmdPopscan(char *text,int arg);
static int CmdScan(char *text,int arg);
static int CmdScore(char *text,int arg);
static int CmdStart(char *text,int arg);
static int CmdStat(char *text,int arg);
static int CmdStock(char *text,int arg);
static int CmdSurrender(char *text,int arg);
static int CmdTable(char *text,int arg);
static int CmdTurn(char *text,int arg);

static struct command commands[]={
     {"POPSCAN",0,CmdPopscan},
     {"DEFEND",0,CmdDefend},
     {"NUKE",0,CmdNuke},
     {"PICK",0,CmdPick},
     {"ERASE",0,CmdErase},
     {"MAKE",0,CmdMake},
     {"X",0,CmdExit},
     {"SCAN",0,CmdScan},
     {"JOIN",0,CmdJoin},
     {"START",0,CmdStart},
     {"TABLE",0,CmdTable},
     {"STOCKPILE",0,CmdStock},
     {"STOCK",0,CmdStock},
     {"DEFENSE",0,CmdDefense},
     {"STAT",0,CmdStat},
     {"PLAY",0,CmdPlay},
     {"PASS",0,CmdPass},
     {"USE",0,CmdPlay},
     {"INCOMING",0,CmdIncoming},
     {"SURRENDER",0,CmdSurrender},
     {"COUNTRY",0,CmdCountry},
     {"SCORE",0,CmdScore},
     {"HIGH",0,CmdHigh},
     {"TURN",0,CmdTurn},
     {"ACTIONS",0,CmdActions}
};
static unsigned ncommands=sizeof(commands)/sizeof(commands[0]);

static struct help topics[]={
     {"DEATH",HLPDEATH},
     {"STARTING",HLPSTART},
     {"TURN",HLPTURN},
     {"MISSILES",HLPMISSL},
     {"ABMS",HLPABMS},
     {"JETS",HLPJETS},
     {"COMMANDS",HLPCOMS},
     {"TABLES",HLPTABL},
     {"TALKING",HLPTALK},
     {"ITEMS",HLPCARD},
     {"SYSOP",HLPSYSOP},
     {"AUTHORS",HLPAUTHR}
};
static unsigned ntopics=sizeof(topics)/sizeof(topics[0]);

/*--- what a Special card can do -----------------------------------------*/

static void SecretAegis(unsigned who);
static void SecretLose(unsigned who);
static void SecretMissile(unsigned who);
static void SecretRevolt(unsigned who);

static struct secret secrets[]={
     {SecretMissile,6,0},
     {SecretMissile,3,1},
     {SecretRevolt,12,1},
     {SecretRevolt,8,0},
     {SecretLose,4,0},
     {SecretAegis,6,0},
     {SecretAegis,3,1}
};
static unsigned nsecrets=sizeof(secrets)/sizeof(secrets[0]);

/*--- the state of the game ----------------------------------------------*/

static int modnum=0;                         /* number of this module      */
static int *pending=NULL;                    /* by line: text was sent, a  */
                                             /*   prompt has to follow     */
struct table *tables=NULL;                   /* the tables                 */
static unsigned decksize=0;                  /* cards in a full deck       */
static int leave=0;                          /* the player leaves          */
struct player *virtuals=NULL;                /* the virtual players        */
static char *vcountry[VIRTUALS]={NULL};      /* the countries they like    */
unsigned nplayers=0;                         /* lines + virtual players    */
unsigned virkick=0;                          /* seconds between two turns  */
int gone=0;                                  /* the player on turn lost    */
msgfile msgs;                                /* HVSGD.MCV                  */
btfile scores;                               /* HVSGD.DAT                  */
static unsigned ntables=0;                   /* GDTABLES: tables           */
static unsigned warlen=0;                    /* WARLEN: rounds of a war    */
static int noise=0;                          /* GDNOISE: text at logon     */
static unsigned warntime=0;                  /* GDWARNT: ticks per warning */
static unsigned maxwarn=0;                   /* GDMAXW: warnings           */
static int vhigh=0;                          /* GDVHIGH: virtual players   */
                                             /*   get into the high scores */

/*--- the application ----------------------------------------------------*/

class Game : public MApplication {
public:
     Game();
     virtual ~Game();
     virtual void Logon();
     virtual void Main();
     virtual void Hangup();
     virtual void DeleteUser(char *uid);
};

static int ActionCommand(void);
static int AddIncoming(unsigned who,char base,char warhead,unsigned from);
static char *Article(char *word,int capital);
static unsigned AskCountry(int help);
static void BeginGame(void);
static int CheckTurn(int turn);
static char *ColorName(char *name);
static void Command(void);
static void CountCards(void);
static char *DealCard(unsigned who,unsigned table);
static void DealIn(unsigned unum);
static void DoAction(unsigned act,char *name);
static char *EndOfLine(char *cp);
static char *EndOfLine2(char *cp);
static void FillDeck(char *deck);
static int FindAnyCard(char *name);
static unsigned FindCountry(char *text);
static unsigned FindHere(unsigned *who,char *word,char **rest);
static void FreeCountry(void);
static void GetLine(void);
static void GiveTurn(unsigned who,unsigned table);
static void InitTables(void);
static void InitVirtuals(void);
static int Invisible(unsigned unum);
static int IsHere(unsigned unum);
static void Kill(unsigned who,unsigned n,unsigned by);
static void ListIncoming(struct player *p);
static void LoadActions(void);
static void LoadCountries(void);
static void Look(void);
static int MatchCommand(char *text,char *name);
static int MayPlay(unsigned unum);
static void PlayGame(void);
static void RemovePlayer(unsigned unum,unsigned table);
static void ResetTimer(unsigned table);
static int RunCommand(void);
static void Send(unsigned unum);
static void ShowHelp(char *topic);
static void ShowPages(int msgnum);
static char *SkipWord(char *cp);
static void StartPlayers(void);
static void TimerTick(void);
static void TrimText(char *str);
static int TryIntercept(unsigned who,struct incoming *in);
static void TurnTimer(unsigned table);
static void VirtualCountry(unsigned n);
static void Whisper(void);
static unsigned WordLength(char *cp);

/* The entry point of the module.                                          */
extern "C" void EXPORT
init__gd(void)
{
     new Game;
}

Game::Game() : MApplication("HVSGD.MDF")
{
     msgs.reset(1);
     scores.reset();
     if (ncards > MAXCARD) {
          catastro("MAJOR CARD CONFUSION: %u <-> %u",MAXCARD,ncards);
     }
     msgs.open("HVSGD.MCV");
     ntables=msgs.numopt(GDTABLES,3,99);
     warlen=msgs.numopt(WARLEN,1,1000);
     virkick=msgs.numopt(VIRKICK,1,30);
     noise=msgs.ynopt(GDNOISE);
     vhigh=msgs.ynopt(GDVHIGH);
     warntime=msgs.numopt(GDWARNT,1,60);
     maxwarn=msgs.numopt(GDMAXW,1,10);
     scores.open("HVSGD.DAT",sizeof(struct score));
     dclvda(sizeof(struct player));
     pending=(int *)alcmem(nterms*sizeof(int));
     setmem(pending,nterms*sizeof(int),0);
     tables=(struct table *)alcmem(ntables*sizeof(struct table));
     setmem(tables,ntables*sizeof(struct table),0);
     virtuals=(struct player *)alcmem(VIRTUALS*sizeof(struct player));
     setmem(virtuals,VIRTUALS*sizeof(struct player),0);
     nplayers=nterms+VIRTUALS;
     CheckReg(msgs.rawmsg(ACTCODE));
     Register();
     ::modnum=modnum;
     InitVirtuals();
     CountCards();
     LoadCountries();
     InitTables();
     LoadActions();
     rtkick(10,TimerTick);
     rtkick(virkick,VirtualTick);
     if (vhigh) {
          rtkick(600,SaveVirtuals);
     }
}

/* Somebody logs on: a text from the game, if the Sysop wants that.        */
void
Game::Logon()
{
     if (noise && !scores.get_eq(NULL,usaptr->userid,0)) {
          msgs.prfrnd(GDBECKC);
          outprf(usrnum);
     }
}

/* The line was dropped.                                                   */
void
Game::Hangup()
{
     if (usrptr->state == ::modnum) {
          if (!Invisible(usrnum)) {
               msgs.prf(OHANGUP,Player(usrnum)->name);
               SendTable(Player(usrnum)->table,usrnum);
          }
          if (Player(usrnum)->playing) {
               msgs.prf(ODISSOLV,countries[Player(usrnum)->country]);
               SendTable(Player(usrnum)->table,usrnum);
               RemovePlayer(usrnum,Player(usrnum)->table);
          }
          else {
               FreeCountry();
          }
          ShowPrompts();
          SaveScore(usrnum);
     }
     HyperKill(usrnum);
}

Game::~Game()
{
     unsigned i;

     if (vhigh) {
          for (i=nterms ; i < nplayers ; i++) {
               SaveScore(i);
          }
     }
     msgs.close();
     scores.close();
}

/* An account was deleted: its record goes too.                            */
void
Game::DeleteUser(char *uid)
{
     if (scores.get_eq(NULL,uid,0)) {
          scores.remove();
     }
}

/*--- a session ----------------------------------------------------------*/

/* A player at the tables, from entering the game until X.                 */
static void
PlayGame(void)
{
     btuxnf(usrnum,0,19);
     Player(usrnum)->name=usaptr->userid;
     Player(usrnum)->table=0;
     Player(usrnum)->playing=0;
     Player(usrnum)->country=NOCOUNTRY;
     Player(usrnum)->letter=0;
     if (!Invisible(usrnum)) {
          msgs.prf(OTHENTER,Player(usrnum)->name);
          SendOthers();
     }
     if (!LoadScore(usrnum)) {
          InsertScore(usrnum);
          msgs.prf(GDENTER);
     }
     else {
          msgs.prf(GDSHORT);
     }
     Look();
     do {
          GetLine();
          if (strlen(input) == 0) {
               if (usrptr->flags&INJOIP) {
                    pending[usrnum]=1;
               }
               else {
                    Look();
               }
          }
          else {
               Command();
          }
     } while (!leave);
     leave=0;
     if (!Invisible(usrnum)) {
          msgs.prf(OTHEXIT,Player(usrnum)->name);
          SendOthers();
     }
     ShowPrompts();
     rstrxf();
     SaveScore(usrnum);
     Player(usrnum)->table=NOTABLE;
}

/* Is the user on this line invisible?                                     */
static int
Invisible(unsigned unum)
{
     if (unum >= nterms) {
          return(0);
     }
#ifdef GCWINNT
     return((int)(usroff(unum)->flags&INVISB));
#else
     return((int)(user[unum].flags&INVISB));
#endif
}

/* Has the player the key to play?                                         */
static int
MayPlay(unsigned unum)
{
     if (unum >= nterms) {
          return(1);
     }
     othusn=unum;
#ifdef GCWINNT
     othusp=usroff(unum);
#else
     othusp=&user[unum];
#endif
     return(OtherHasKey(msgs.rawmsg(GDGAMKEY),unum));
}

/* The user gives his country back.                                        */
static void
FreeCountry(void)
{
     if (Player(usrnum)->country != NOCOUNTRY) {
          tables[Player(usrnum)->table].taken[Player(usrnum)->country]=0;
          Player(usrnum)->country=NOCOUNTRY;
     }
}

/* Sends the output buffer to a player; a prompt will follow.              */
static void
Send(unsigned unum)
{
     if (unum < nterms) {
          outprf(unum);
          pending[unum]=1;
     }
     else {
          clrprf();
     }
}

static char *prompt="\x1b[1;36m:";           /* the prompt                 */
static char *turnprompt="\x1b[1;36m>";       /* the one of who is on turn  */

/* Sends a prompt to everybody who was sent something.                     */
void
ShowPrompts(void)
{
     unsigned i;

     msgs.prfstr(prompt);
     for (i=0 ; i < nterms ; i++) {
          if (pending[i]) {
               pending[i]=0;
               if (Player(i)->playing
                && tables[Player(i)->table].turn == i) {
                    clrprf();
                    msgs.prfstr(turnprompt);
                    outprf(i);
                    msgs.prfstr(prompt);
               }
               else {
                    outprf(i);
               }
          }
     }
     clrprf();
}

/* Sends what there is to the user and waits for a line of input.  The two
   pointers are compared as huge ones, by their addresses.                 */
static void
GetLine(void)
{
     if ((char huge *)prfptr != (char huge *)prfbuf) {
          Send(usrnum);
     }
     ShowPrompts();
     LineInput();
     TrimText(input);
}

/* The next of the others at the user's table, or NULL; mayplay: only      */
/* those who have the key.  Invisible users are left out.                  */
static struct player *
NextHere(unsigned *pos,int mayplay)
{
     int table;
     unsigned i;

     table=Player(usrnum)->table;
     for (i=*pos ; i < nplayers ; i++) {
          if (usrnum != i && AtTable(i,table) && (!mayplay || MayPlay(i))
           && (i >= nterms || !Invisible(i))) {
               *pos=i+1;
               return(Player(i));
          }
     }
     return(NULL);
}

/* How many others are at the user's table?                                */
static unsigned
CountHere(int mayplay)
{
     unsigned n=0;
     unsigned pos=0;

     for (;;) {
          if (NextHere(&pos,mayplay) == NULL) {
               break;
          }
          n++;
     }
     return(n);
}

/* Tells the user who is at the table.                                     */
static void
Look(void)
{
     struct player *p;
     unsigned pos=0;
     unsigned n;

     msgs.prf(UBHERE,Player(usrnum)->table+1);
     n=CountHere(0);
     switch (n) {
     case 0:
          msgs.prf(UBALONE);
          break;
     case 1:
          p=NextHere(&pos,0);
          msgs.prf(ONEGUY,p->name);
          break;
     case 2:
          p=NextHere(&pos,0);
          msgs.prf(TWOINTRO,p->name);
          p=NextHere(&pos,0);
          msgs.prf(TWOEND,p->name);
          break;
     default:
          msgs.prf(NINTRO);
          while (n > 1) {
               p=NextHere(&pos,0);
               msgs.prf(NUSER,p->name);
               n--;
          }
          p=NextHere(&pos,0);
          msgs.prf(NEND,p->name);
          break;
     }
     msgs.prf(BLURB);
}

/* Sends the output buffer to the others at the user's table.              */
void
SendOthers(void)
{
     int table;
     unsigned i;

     table=Player(usrnum)->table;
     for (i=0 ; i < nterms ; i++) {
#ifdef GCWINNT
          if (usroff(i)->usrcls == ACTUSR && usroff(i)->state == modnum
           && usrnum != i && Player(i)->table == table) {
#else
          if (user[i].usrcls == ACTUSR && user[i].state == modnum
           && usrnum != i && Player(i)->table == table) {
#endif
               Send(i);
          }
     }
     clrprf();
}

/* The same, but not to one of them.                                       */
static void
SendExcept(unsigned unum)
{
     int table;
     unsigned i;

     table=Player(usrnum)->table;
     for (i=0 ; i < nterms ; i++) {
#ifdef GCWINNT
          if (usroff(i)->usrcls == ACTUSR && usroff(i)->state == modnum
           && usrnum != i && i != unum && Player(i)->table == table) {
#else
          if (user[i].usrcls == ACTUSR && user[i].state == modnum
           && usrnum != i && i != unum && Player(i)->table == table) {
#endif
               Send(i);
          }
     }
     clrprf();
}

/* Sends the output buffer to everybody at a table but one.                */
void
SendTable(int table,unsigned unum)
{
     unsigned i;

     for (i=0 ; i < nterms ; i++) {
#ifdef GCWINNT
          if (usroff(i)->usrcls == ACTUSR && usroff(i)->state == modnum
           && i != unum && Player(i)->table == table) {
#else
          if (user[i].usrcls == ACTUSR && user[i].state == modnum
           && i != unum && Player(i)->table == table) {
#endif
               Send(i);
          }
     }
     clrprf();
}

/* Handles a line of input.                                                */
static void
Command(void)
{
     int done=0;
     char *cp;

     if (pfnlvl >= 2) {
          done=1;
          msgs.prf(UPROFANE);
     }
     cp=strchr(input,0)-1;
     if (cp > input && *cp == '-') {
          done=1;
          msgs.prf(ABORTD);
          input[0]=0;
     }
     if (sameto("HELP",input) || sameto("?",input)) {
          done=1;
          ShowHelp(SkipWord(input));
     }
     if (!done) {
          done=RunCommand();
     }
     if (!done) {
          Talk();
     }
}

/* "/name text": a text for one player.                                    */
static void
Whisper(void)
{
     int table;
     int found;
     unsigned who;
     unsigned len;
     char *text;
     int save;
     unsigned n;
     unsigned count;

     table=Player(usrnum)->table;
     found=0;
     len=WordLength(input+1);
     if (strlen(input+1) == 0) {
          msgs.prf(WHISHELP);
          return;
     }
     for (who=0 ; who < nplayers ; who++) {
          if (usrnum != who && AtTable(who,table)) {
               n=strlen(Player(who)->name);
               if (n < len) {
                    n=len;
               }
               if (strnicmp(input+1,Player(who)->name,n) == 0) {
                    text=input+1+n;
                    found=1;
                    break;
               }
          }
     }
     if (!found) {
          count=FindHere(&who,input+1,&text);
          if (count == 0) {
               msgs.prf(WHIWHO);
               return;
          }
          if (count > 1) {
               msgs.prf(WHIAMBI);
               return;
          }
     }
     TrimText(text);
     if (strlen(text) == 0) {
          msgs.prf(WHISWHAT);
          return;
     }
     msgs.prf(OWHISP,Player(usrnum)->name,text);
     Send(who);
     msgs.prf(WHISOK,Player(who)->name);
     if (who < nterms) {
          return;
     }
     if (usrnum < nterms && msgs.hasmkey(GDSYSKEY)) {
          save=usrnum;
          Send(usrnum);
          usrnum=who;
          strcpy(input,text);
          Talk();
          clrprf();
          usrnum=save;
     }
     else if (usrnum < nterms) {
          msgs.prf(OWHISP,Player(who)->name,PickLine(VWHISP,NULL,ANYLINE));
     }
}

/* The length of the first word.                                           */
static unsigned
WordLength(char *cp)
{
     unsigned n=0;

     while (*cp != ' ' && *cp != 0) {
          n++;
          cp++;
     }
     return(n);
}

/* How many others at the table have a name that begins like this?  Sets   */
/* the number of the last one, and where the text goes on.                 */
static unsigned
FindHere(unsigned *who,char *word,char **rest)
{
     unsigned len;
     unsigned n;
     unsigned i;

     len=WordLength(word);
     n=0;
     for (i=0 ; i < nplayers ; i++) {
          if (usrnum != i && AtTable(i,Player(usrnum)->table)
           && strnicmp(word,Player(i)->name,len) == 0) {
               *rest=word+len;
               *who=i;
               n++;
          }
     }
     return(n);
}

/* One string of a list that ends with an empty one.  (not used)           */
static char *
RandomString(char **list)
{
     unsigned n=0;
     unsigned pick;

     while (*list[n] != 0) {
          n++;
     }
     pick=rand()%n;
     return(list[pick]);
}

/* Is the line an action word, with or without a name?                     */
static int
ActionCommand(void)
{
     int found=0;
     unsigned i;
     char *name;

     parsin();
     for (i=0 ; i < nactions ; i++) {
          if (stricmp(margv[0],actions[i]) == 0) {
               found=1;
               name=input+strlen(margv[0]);
               break;
          }
     }
     rstrin();
     if (found) {
          DoAction(i,name);
     }
     return(found);
}

static char acttext[100]={0};                /* text of an action          */

/* Shows an action to the table.  The message of an action has its word,   */
/* the text without a name, the two with a name, and then what is done.    */
static void
DoAction(unsigned act,char *name)
{
     unsigned len;
     unsigned n;
     int found;
     char *format;
     int msgnum;

     msgnum=act;
     msgnum+=ACT1;
     found=0;
     TrimText(name);
     len=strlen(name);
     n=rand()%actcounts[act]+3;
     strcpy(acttext,PickLine(msgnum,NULL,n));
     if (len == 0) {
          msgs.prf(ACTBEG);
          format=PickLine(msgnum,NULL,1);
          msgs.prfstr(format,ColorName(Player(usrnum)->name),acttext);
          msgs.prfstr("\r");
          SendOthers();
          msgs.prf(ACTSIMP);
     }
     else {
          for (othusn=0 ; othusn < nplayers ; othusn++) {
               if (othusn != usrnum
                && AtTable(othusn,Player(usrnum)->table)
                && strnicmp(name,Player(othusn)->name,len) == 0) {
                    msgs.prf(ACTBEG);
                    format=PickLine(msgnum,NULL,2);
                    msgs.prfstr(format,ColorName(Player(usrnum)->name),
                                "you",acttext);
                    msgs.prfstr("\r");
                    Send(othusn);
                    msgs.prf(ACTBEG);
                    msgs.prfstr(format,ColorName(Player(usrnum)->name),
                                ColorName(Player(othusn)->name),acttext);
                    msgs.prfstr("\r");
                    SendExcept(othusn);
                    msgs.prf(ACTSIMP);
                    found=1;
                    break;
               }
          }
          if (!found) {
               msgs.prf(WHIWHO);
          }
     }
}

/* The text after the first word.                                          */
static char *
SkipWord(char *cp)
{
     while (*cp != 0 && *cp != ' ') {
          cp++;
     }
     while (*cp != 0 && *cp == ' ') {
          cp++;
     }
     return(cp);
}

/* Runs a command; 0 if the line is none.                                  */
static int
RunCommand(void)
{
     int (*rouptr)(char *text,int arg);
     int done=0;
     unsigned i;

     for (i=0 ; i < ncommands ; i++) {
          if (MatchCommand(input,commands[i].name)) {
               rouptr=commands[i].rouptr;
               done=(*rouptr)(SkipWord(input),commands[i].arg);
               if (done) {
                    break;
               }
          }
     }
     return(done);
}

/*--- commands: the tables -----------------------------------------------*/

/* X                                                                       */
static int
CmdExit(char *,int)
{
     if (Player(usrnum)->playing) {
          msgs.prf(UCANTGO);
     }
     else {
          FreeCountry();
          leave=1;
     }
     return(1);
}

/* SCAN: who is in the game                                                */
static int
CmdScan(char *,int)
{
     msgs.prf(SCANHDR);
     for (othusn=0 ; othusn < nplayers ; othusn++) {
          if (IsHere(othusn)
           && ((othusn < nterms && !Invisible(othusn))
            || othusn >= nterms)) {
               msgs.prf(SCANLIN,Player(othusn)->table+1,
                        Player(othusn)->name,
                        RankName(Player(othusn)->allkilled));
          }
     }
     msgs.prfstr("\r");
     return(1);
}

/* JOIN table                                                              */
static int
CmdJoin(char *text,int)
{
     unsigned n;

     if (Player(usrnum)->playing) {
          msgs.prf(UCANTGO);
     }
     else {
          TrimText(text);
          n=atoi(text);
          if (n < 1 || n > ntables) {
               msgs.prf(JOINHLP,ntables);
          }
          else {
               n--;
               if (Player(usrnum)->table == n) {
                    msgs.prf(JOINALR);
               }
               else {
                    FreeCountry();
                    if (!Invisible(usrnum)) {
                         msgs.prf(OTHEXIT,Player(usrnum)->name);
                         SendOthers();
                    }
                    Player(usrnum)->table=n;
                    if (!Invisible(usrnum)) {
                         msgs.prf(OTHENTER,Player(usrnum)->name);
                         SendOthers();
                    }
                    Look();
               }
          }
     }
     return(1);
}

/* START: begin a game                                                     */
static int
CmdStart(char *,int)
{
     unsigned n;

     n=CountHere(1);
     if (!Invisible(usrnum)) {
          n++;
     }
     if (!MayPlay(usrnum)) {
          msgs.prf(UNOAXS);
     }
     else if (tables[Player(usrnum)->table].inuse) {
          msgs.prf(PLAYALR);
     }
     else if (n < 2) {
          msgs.prf(NOTENUF,2);
     }
     else if (n > COUNTRIES) {
          msgs.prf(TOOMANY,COUNTRIES);
     }
     else {
          tables[Player(usrnum)->table].inuse=1;
          BeginGame();
     }
     return(1);
}

/* Is somebody at a table on this line?                                    */
static int
IsHere(unsigned unum)
{
     int here=0;

     if ((unum >= nterms && unum < nterms+VIRTUALS)
#ifdef GCWINNT
      || (usroff(unum)->state == modnum && usroff(unum)->usrcls == ACTUSR)) {
#else
      || (user[unum].state == modnum && user[unum].usrcls == ACTUSR)) {
#endif
          here=1;
     }
     if (Player(unum)->table == NOTABLE) {
          here=0;
     }
     return(here);
}

/* Is he, not being invisible, at this table?                              */
int
AtTable(unsigned unum,int table)
{
     int here=0;

     if (Invisible(unum)) {
          return(0);
     }
     if (IsHere(unum) && Player(unum)->table == table) {
          here=1;
     }
     return(here);
}

/* Is he, invisible or not, at this table?                                 */
static int
IsAtTable(unsigned unum,int table)
{
     int here=0;

     if (IsHere(unum) && Player(unum)->table == table) {
          here=1;
     }
     return(here);
}

/* The data of a player: of a line, or, above those, of a virtual player.  */
struct player *
Player(unsigned unum)
{
     if (unum < nterms) {
          return((struct player *)vdaoff(unum));
     }
     return(&virtuals[unum-nterms]);
}

/* Sets up the virtual players.                                            */
static void
InitVirtuals(void)
{
     char *cp;
     unsigned i;

     for (i=0 ; i < VIRTUALS ; i++) {
          cp=PickLine(VNAMES,NULL,i);
          virtuals[i].name=alcdup(cp);
          virtuals[i].table=msgs.numopt(TABLE1+i,1,99)-1;
          virtuals[i].playing=0;
          virtuals[i].country=NOCOUNTRY;
          virtuals[i].letter=0;
          cp=PickLine(VCOUNT,NULL,i);
          vcountry[i]=alcdup(cp);
          if (!vhigh) {
               if (scores.get_eq(NULL,cp,0)) {
                    scores.remove();
               }
          }
          else {
               if (!LoadScore(nterms+i)) {
                    InsertScore(nterms+i);
               }
          }
     }
}

/*--- a game -------------------------------------------------------------*/

/* Begins a game at the user's table.                                      */
static void
BeginGame(void)
{
     FillDeck(tables[Player(usrnum)->table].deck);
     tables[Player(usrnum)->table].nplayers=0;
     tables[Player(usrnum)->table].inuse=1;
     tables[Player(usrnum)->table].hit=0;
     tables[Player(usrnum)->table].war=0;
     tables[Player(usrnum)->table].target=NOBODY;
     msgs.prf(OBEGINED,Player(usrnum)->name);
     SendOthers();
     msgs.prf(UBEGINED);
     Send(usrnum);
     StartPlayers();
}

/* Counts the cards of a full deck.                                        */
static void
CountCards(void)
{
     unsigned i;

     decksize=0;
     for (i=0 ; i < ncards ; i++) {
          if (!(cards[i].flags&NOTDEALT)) {
               decksize+=cards[i].count;
          }
     }
}

/* Sets up the tables.                                                     */
static void
InitTables(void)
{
     unsigned i;

     for (i=0 ; i < ntables ; i++) {
#ifdef GCWINNT
          tables[i].deck=(char *)alcmem(decksize);
#else
          tables[i].deck=alcmem(decksize);
#endif
          tables[i].target=NOBODY;
     }
     for (i=0 ; i < VIRTUALS ; i++) {
          VirtualCountry(i);
     }
}

/* Makes a full deck.                                                      */
static void
FillDeck(char *deck)
{
     unsigned i;
     unsigned j;

     for (i=0 ; i < ncards ; i++) {
          if (!(cards[i].flags&NOTDEALT)) {
               for (j=0 ; j < cards[i].count ; j++) {
                    *deck=i;
                    deck++;
               }
          }
     }
}

/* How many cards are left in the deck?                                    */
static unsigned
CardsLeft(char *deck)
{
     unsigned n=0;
     unsigned i;

     for (i=0 ; i < decksize ; i++,deck++) {
          if (*deck != 0) {
               n++;
          }
     }
     return(n);
}

/* Takes a card from the deck, which is made new when it is empty.         */
static char
DrawCard(char *deck)
{
     unsigned n;
     char card;
     unsigned skip;
     unsigned i;

     n=CardsLeft(deck);
     card=0;
     if (n == 0) {
          FillDeck(deck);
          n=CardsLeft(deck);
     }
     skip=rand()%n;
     for (i=0 ; i < decksize ; i++) {
          if (deck[i] != 0) {
               if (skip == 0) {
                    card=deck[i];
                    break;
               }
               skip--;
          }
     }
     NOTRACE(card);
     deck[i]=0;
     return(card);
}

/* How many countries are free at the user's table?                        */
static unsigned
FreeCountries(void)
{
     char *taken;
     unsigned n;
     unsigned i;

     taken=tables[Player(usrnum)->table].taken;
     n=0;
     for (i=0 ; i < COUNTRIES ; i++,taken++) {
          if (*taken == 0) {
               n++;
          }
     }
     return(n);
}

/* Deals the cards; the first player gets the turn.                        */
static void
StartPlayers(void)
{
     int table;
     char letter;
     int first;
     unsigned i;

     table=Player(usrnum)->table;
     letter='A';
     first=1;
     for (i=0 ; i < nplayers ; i++) {
          if (AtTable(i,table) && MayPlay(i)) {
               tables[Player(usrnum)->table].nplayers++;
               Player(i)->letter=letter++;
               DealIn(i);
               if (first) {
                    first=0;
                    GiveTurn(i,table);
               }
          }
     }
}

/* Clears a table after a game.                                            */
static void
EndGame(unsigned table)
{
     unsigned i;

     for (i=0 ; i < nplayers ; i++) {
          if (AtTable(i,table)) {
               Player(i)->country=NOCOUNTRY;
               Player(i)->playing=0;
               Player(i)->letter=0;
               Player(i)->card=0;
               Player(i)->base=0;
               Player(i)->bombturns=0;
          }
     }
     setmem(tables[table].taken,COUNTRIES,0);
     tables[table].inuse=0;
     tables[table].target=NOBODY;
     for (i=0 ; i < VIRTUALS ; i++) {
          if (virtuals[i].table == table) {
               VirtualCountry(i);
          }
     }
}

/* TABLE: the players of this game                                         */
static int
CmdTable(char *,int)
{
     int any=0;
     char *name;
     unsigned i;

     msgs.prf(TABLEHDR);
     for (i=0 ; i < nplayers ; i++) {
          if (AtTable(i,Player(usrnum)->table) && Player(i)->playing) {
               any=1;
               if (Player(i)->card == 0) {
                    name="(Nothing)";
               }
               else {
                    name=cards[Player(i)->card].name;
               }
               msgs.prf(TABLELIN,countries[Player(i)->country],
                        Player(i)->name,name);
          }
     }
     if (!any) {
          msgs.prf(NOGAME);
     }
     else if (tables[Player(usrnum)->table].war > 0) {
          msgs.prf(INWAR);
     }
     msgs.prfstr("\r");
     return(1);
}

/* A number from lo to hi.                                                 */
static unsigned
RandomRange(unsigned lo,unsigned hi)
{
     unsigned n;
     unsigned r;

     n=hi-lo;
     r=rand()%(n+1);
     return(lo+r);
}

/* Gives a player a country, a population and his first cards.             */
static void
DealIn(unsigned unum)
{
     struct player *p;
     unsigned n;
     unsigned skip;
     char card;
     unsigned i;

     p=Player(unum);
     if (p->country == NOCOUNTRY) {
          n=FreeCountries();
          skip=rand()%n;
          for (i=0 ; i < COUNTRIES ; i++) {
               if (tables[Player(usrnum)->table].taken[i] == 0) {
                    if (skip == 0) {
                         break;
                    }
                    skip--;
               }
          }
          Player(unum)->country=i;
          tables[Player(usrnum)->table].taken[i]=1;
          msgs.prf(UCOUNTRY,countries[i]);
     }
     else {
          msgs.prf(ACOUNTRY,countries[p->country]);
     }
     msgs.prf(DEFCOLOR);
     p->popul=RandomRange(220,280);
     p->playing=1;
     p->killed=0;
     p->card=0;
     setmem(p->cards,ncards,0);
     setmem(p->defs,ncards,0);
     setmem(p->incoming,sizeof(p->incoming),0);
     p->nincoming=0;
     for (i=0 ; i < HANDSIZE ; i++) {
          card=DrawCard(tables[Player(usrnum)->table].deck);
          p->cards[card]++;
     }
     Send(unum);
}

/* Lists the cards a player has of each kind.                              */
static void
ListCards(char *hand)
{
     int any=0;
     unsigned i;

     for (i=0 ; i < ncards ; i++) {
          if (hand[i] != 0) {
               any=1;
               msgs.prf(CARDLIN,hand[i],cards[i].name);
          }
     }
     if (!any) {
          msgs.prf(NOCARDS);
     }
}

/* STOCKPILE: the cards                                                    */
static int
CmdStock(char *,int)
{
     if (CheckTurn(0)) {
          msgs.prf(CARDHDR);
          ListCards(Player(usrnum)->cards);
     }
     return(1);
}

/* DEFENSE: the defenses                                                   */
static int
CmdDefense(char *,int)
{
     if (CheckTurn(0)) {
          msgs.prf(DEFHDR);
          ListCards(Player(usrnum)->defs);
     }
     return(1);
}

/*--- the turns ----------------------------------------------------------*/

/* Gives the turn to the next player.  A round in which nobody was hit     */
/* brings the end of the war closer.                                       */
void
NextTurn(unsigned table)
{
     unsigned tries=200;
     unsigned who;

     who=tables[table].turn+1;
     if (!tables[table].inuse) {
          return;
     }
     while (tries > 0) {
          if (who >= nplayers) {
               if (!tables[table].hit) {
                    if (tables[table].war) {
                         tables[table].war--;
                         if (tables[table].war == 0) {
                              msgs.prf(NOMOWAR);
                              SendTable(table,NOBODY);
                         }
                    }
               }
               else {
                    tables[table].hit=0;
               }
               who=0;
          }
          if (IsAtTable(who,table) && Player(who)->playing) {
               break;
          }
          tries--;
          who++;
          if (tries == 0) {
               catastro("Cannot find new player to give turn to!!");
          }
     }
     GiveTurn(who,table);
}

/* Gives a player a card and the turn.                                     */
static void
GiveTurn(unsigned who,unsigned table)
{
     char *name;

     tables[table].timer=warntime;
     tables[table].turn=who;
     tables[table].warns=0;
     tables[table].spare2=0;
     name=DealCard(who,table);
     msgs.prf(YOURTURN,name);
     if (Player(who)->nincoming > 0) {
          msgs.prf(INCOMWRN);
          ListIncoming(Player(who));
     }
     Send(who);
     if (Player(who)->bombturns > 0
      && cards[Player(who)->card].type == BOMBER) {
          Player(who)->bombturns--;
          if (Player(who)->bombturns == 0) {
               Player(who)->card=0;
               msgs.prf(DEDBOMBR);
               Send(who);
          }
     }
     switch (cards[Player(who)->card].type) {
     case BOMBER:
          msgs.prf(BREADY);
          Send(who);
          break;
     case MISSILE:
          msgs.prf(MREADY,cards[Player(who)->card].name);
          Send(who);
          break;
     default:
          break;
     }
}

/* Every ten seconds: the clocks of the tables.                            */
static void
TimerTick(void)
{
     unsigned i;

     for (i=0 ; i < ntables ; i++) {
          if (tables[i].inuse) {
               TurnTimer(i);
          }
     }
     rtkick(10,TimerTick);
}

/* Warns a player who takes too long, and in the end throws him out.       */
static void
TurnTimer(unsigned table)
{
     struct table *t;

     t=&tables[table];
     t->timer--;
     if (t->timer == 0) {
          t->warns++;
          t->timer=warntime;
          if (t->warns > maxwarn) {
               msgs.prf(UEJECT);
               Send(t->turn);
               msgs.prf(OEJECT,countries[Player(t->turn)->country]);
               SendTable(table,t->turn);
               t->warns=0;
               RemovePlayer(t->turn,table);
          }
          else {
               msgs.prf(WARNING);
               Send(t->turn);
          }
     }
     ShowPrompts();
}

/* Does the user play, and (turn) is it his turn?                          */
static int
CheckTurn(int turn)
{
     int ok=1;

     if (!Player(usrnum)->playing) {
          ok=0;
          msgs.prf(NOTPLAYN);
     }
     else if (turn && tables[Player(usrnum)->table].turn != usrnum) {
          ok=0;
          msgs.prf(NOTNOW);
     }
     return(ok);
}

/* The last player left at a table wins.                                   */
static void
Winner(unsigned table)
{
     int found=0;
     unsigned i;

     for (i=0 ; i < nplayers ; i++) {
          if (AtTable(i,table) && Player(i)->playing) {
               found=1;
               if (Player(i)->killed > 0) {
                    Player(i)->wins++;
                    msgs.prf(UWINNED,NumText(Player(i)->killed));
                    Send(i);
                    msgs.prf(OWINNED,countries[Player(i)->country],
                             Player(i)->name);
               }
               else {
                    msgs.prf(UDEFAULT);
                    Send(i);
                    msgs.prf(ODEFAULT,countries[Player(i)->country],
                             Player(i)->name);
               }
               SendTable(table,i);
               EndGame(table);
               if (usrnum < nterms) {
                    SaveScore(i);
               }
               else if (vhigh) {
                    SaveScore(i);
               }
               break;
          }
     }
     if (!found) {
          (*debug_log)("Winner is missing!");
     }
}

/* Takes a player out of the game.                                         */
static void
RemovePlayer(unsigned unum,unsigned table)
{
     struct player *p;
     struct table *t;
     unsigned i;
     unsigned j;

     p=Player(unum);
     t=&tables[table];
     p->playing=0;
     t->nplayers--;
     for (i=0 ; i < nplayers ; i++) {
          if (IsHere(i) && Player(i)->playing
           && Player(i)->table == table) {
               for (j=0 ; j < Player(i)->nincoming ; j++) {
                    if (Player(i)->incoming[j].from == unum) {
                         Player(i)->incoming[j].from=NOBODY;
                    }
               }
          }
     }
     if (t->nplayers == 1) {
          Winner(table);
     }
     else if (t->turn == unum) {
          NextTurn(table);
     }
     else {
          gone=0;
     }
}

/* SURRENDER                                                               */
static int
CmdSurrender(char *,int)
{
     if (CheckTurn(0)) {
          msgs.prf(OSURREN,countries[Player(usrnum)->country]);
          SendOthers();
          msgs.prf(USURREN);
          Send(usrnum);
          RemovePlayer(usrnum,Player(usrnum)->table);
     }
     return(1);
}

static char popbar[401]={0};                 /* bar of the population      */

/* STAT: how the user stands                                               */
static int
CmdStat(char *,int)
{
     char *active;
     char *killed;
     unsigned n;

     if (CheckTurn(0)) {
          setmem(popbar,sizeof(popbar),0);
          n=Player(usrnum)->popul/10+1;
          if (n >= sizeof(popbar)-1) {
               n=sizeof(popbar)-1;
          }
          setmem(popbar,n,2);
          if (Player(usrnum)->card == 0) {
               active="(Nothing active)";
          }
          else {
               active=cards[Player(usrnum)->card].name;
          }
          if (Player(usrnum)->killed == 0) {
               killed="(Nobody... yet!)";
          }
          else {
               killed=NumText(Player(usrnum)->killed);
          }
          if (!(usaptr->ansifl&ANSON)) {
               msgs.prf(USTATNAN,Player(usrnum)->popul,active,killed);
          }
          else {
               msgs.prf(USTAT,popbar,Player(usrnum)->popul,active,killed);
          }
     }
     return(1);
}

/*--- playing a card -----------------------------------------------------*/

/* The card of the user with this name, or NOTHING.                        */
static unsigned
FindCard(char *name)
{
     unsigned card=NOTHING;
     unsigned len;
     char *hand;
     int any;
     unsigned i;

     len=strlen(name);
     any=0;
     hand=Player(usrnum)->cards;
     for (i=0 ; i < ncards ; i++) {
          if (hand[i] > 0 && strnicmp(name,cards[i].name,len) == 0) {
               if (any) {
                    card=NOTHING;
                    any=1;
                    msgs.prf(AMBICARD);
                    break;
               }
               any=1;
               card=i;
          }
     }
     if (!any) {
          msgs.prf(NOFOCARD);
     }
     return(card);
}

/* Plays a card; 1 if that was all right.                                  */
static int
PlayCard(unsigned card)
{
     int (*rouptr)(int card);

     rouptr=cards[card].play;
     if (rouptr == NULL) {
          catastro("OH NO!  NULL PFNCARD: %u",card);
     }
     return((*rouptr)(card));
}

/* PASS: play nothing                                                      */
static int
CmdPass(char *,int)
{
     if (CheckTurn(1)) {
          msgs.prf(PASSPLAY);
          Send(usrnum);
          Resolve(usrnum);
          if (!gone) {
               NextTurn(Player(usrnum)->table);
          }
     }
     return(1);
}

/* PLAY card                                                               */
static int
CmdPlay(char *text,int)
{
     unsigned card;
     int ok;

     if (CheckTurn(1)) {
          card=FindCard(text);
          if (card != NOTHING) {
               ok=PlayCard(card);
               if (ok && !gone) {
                    Resolve(usrnum);
                    Player(usrnum)->cards[card]--;
                    if (!gone) {
                         NextTurn(Player(usrnum)->table);
                    }
               }
          }
     }
     gone=0;
     return(1);
}

/* Tells the others that the user has a missile or a bomber ready.         */
void
TellPlayed(struct card *cp)
{
     if (cp->type == MISSILE || cp->type == MIRV) {
          msgs.prf(OPLAYED,countries[Player(usrnum)->country],cp->name);
     }
     if (cp->type == BOMBER) {
          msgs.prf(OBOMBRD,countries[Player(usrnum)->country],cp->name);
     }
     SendOthers();
}

static int
PlayMissile(int card)
{
     struct card *cp;

     cp=&cards[card];
     TellPlayed(cp);
     Player(usrnum)->card=card;
     Player(usrnum)->base=0;
     msgs.prf(MISLPLAY,cp->name);
     Send(usrnum);
     return(1);
}

static int
PlayMirv(int card)
{
     struct card *cp;

     cp=&cards[card];
     TellPlayed(cp);
     Player(usrnum)->card=card;
     Player(usrnum)->base=0;
     msgs.prf(MIRVPLAY,cp->name);
     Send(usrnum);
     return(1);
}

/* Puts a card among the user's defenses.                                  */
int
AddDefense(int card)
{
     Player(usrnum)->defs[card]++;
     return(1);
}

static int
PlayDefense(int card)
{
     struct card *cp;

     cp=&cards[card];
     AddDefense(card);
     msgs.prf(OTHDEFN,countries[Player(usrnum)->country]);
     SendOthers();
     msgs.prf(UPLAYDEF,cp->name);
     Send(usrnum);
     return(1);
}

/* Gives a player a card from the deck; its name.                          */
static char *
DealCard(unsigned who,unsigned table)
{
     char *name;
     unsigned card;

     card=DrawCard(tables[table].deck);
     name=cards[card].name;
     if (Player(who)->cards[card] < 100) {
          Player(who)->cards[card]++;
     }
     return(name);
}

/* Asks for a country; its player, or NOTHING if the game is over.         */
static unsigned
AskCountry(int help)
{
     int done=0;
     unsigned who=NOTHING;

     ResetTimer(Player(usrnum)->table);
     do {
          msgs.prf(ACQPROM);
          GetLine();
          if (!Player(usrnum)->playing) {
               who=NOTHING;
               break;
          }
          switch (toupper(input[0])) {
          case 0:
               break;
          case '?':
               msgs.prf(help);
               break;
          default:
               if (stricmp(input,"TABLE") == 0) {
                    CmdTable(NULL,0);
               }
               else {
                    who=FindCountry(input);
                    if (who != NOBODY) {
                         done=1;
                    }
               }
          }
     } while (!done);
     return(who);
}

/* Fires the MIRV missile with all the warheads of this kind, up to ten.   */
static void
LaunchMirv(int card)
{
     unsigned n;
     unsigned who;

     n=Player(usrnum)->cards[card];
     if (n > 10) {
          n=10;
     }
     Player(usrnum)->cards[card]-=n-1;
     msgs.prf(LAUNCHMV,n);
     who=AskCountry(BOMBHELP);
     if (who != NOTHING) {
          Player(usrnum)->base=Player(usrnum)->card;
          Player(usrnum)->card=card;
          Launch(who,n);
          Player(usrnum)->card=0;
     }
}

static int
PlayWarhead(int card)
{
     struct card *cp;
     struct card *active;
     unsigned who;
     int ok;

     cp=&cards[card];
     active=&cards[Player(usrnum)->card];
     ok=0;
     switch (active->type) {
     case MISSILE:
          if (cp->level > active->level) {
               msgs.prf(BOMB2BIG);
               return(0);
          }
          Player(usrnum)->base=Player(usrnum)->card;
          Player(usrnum)->card=card;
          msgs.prf(BOMBGOOD);
          who=AskCountry(BOMBHELP);
          if (who != NOTHING) {
               ok=Launch(who,0);
          }
          Player(usrnum)->card=0;
          return(ok);
     case BOMBER:
          if (cp->level == 6) {
               msgs.prf(NOBOMBR);
               return(0);
          }
          msgs.prf(BOMBEROK);
          who=AskCountry(BOMBERHL);
          if (who != NOTHING) {
               BombRun(usrnum,who,card);
          }
          return(1);
     case MIRV:
          if (cp->level != 1) {
               msgs.prf(NOBIG10);
               return(0);
          }
          LaunchMirv(card);
          break;
     default:
          Player(usrnum)->card=0;
          msgs.prf(HEADPLAY,cp->name);
          Send(usrnum);
          break;
     }
     return(1);
}

/* The player whose country has this name, or NOBODY.                      */
static unsigned
FindCountry(char *text)
{
     unsigned len;
     unsigned n;
     unsigned who;
     char *name;
     unsigned i;

     len=strlen(text);
     n=0;
     for (i=0 ; i < nplayers ; i++) {
          if (AtTable(i,Player(usrnum)->table) && Player(i)->playing) {
               name=countries[Player(i)->country];
               if (strnicmp(name,text,len) == 0) {
                    who=i;
                    n++;
               }
          }
     }
     switch (n) {
     case 0:
          msgs.prf(ACQNONAM);
          return(NOBODY);
     case 1:
          if (usrnum == who) {
               msgs.prf(ACQNOTU);
               who=NOBODY;
          }
          return(who);
     default:
          msgs.prf(ACQAMBI);
          return(NOBODY);
     }
}

/* Fires at a player: the active warhead, or n of them with a MIRV.        */
int
Launch(unsigned who,unsigned n)
{
     struct player *p;
     char *name;
     unsigned base;
     unsigned i;

     p=Player(usrnum);
     name=cards[Player(usrnum)->base].name;
     msgs.prf(NLAUNCH,countries[Player(who)->country]);
     Send(usrnum);
     msgs.prf(OLAUNCH,Article(name,1),name,
              countries[Player(usrnum)->country]);
     Send(who);
     msgs.prf(OLAUNCHR,Article(name,1),name,
              countries[Player(usrnum)->country],
              countries[Player(who)->country]);
     SendExcept(who);
     if (n > 0) {
          base=FindCardType(MISSILE,1);
          for (i=0 ; i < n ; i++) {
               AddIncoming(who,base,p->card,usrnum);
          }
     }
     else {
          AddIncoming(who,p->base,p->card,usrnum);
     }
     return(1);
}

/* A player loses n million people, and perhaps the game.                  */
static void
Kill(unsigned who,unsigned n,unsigned by)
{
     struct player *p;
     unsigned i;

     p=Player(who);
     if (p->popul <= n) {
          int over=0;
          int rest=p->popul-n;

          gone=1;
          if (rest < -40) {
               over=1;
          }
          p->popul=0;
          if (over) {
               msgs.prf(UOVERK);
               if (by != NOBODY && Player(by)->playing) {
                    Player(by)->overkills++;
               }
          }
          else {
               msgs.prf(UNUKED);
          }
          Send(who);
          if (over) {
               msgs.prf(OOVERK,countries[p->country]);
          }
          else {
               msgs.prf(ONUKED,countries[p->country]);
          }
          SendTable(p->table,who);
          if (by != NOBODY && Player(by)->playing) {
               char *to=Player(by)->cards;
               char *from=p->cards;

               Player(by)->nuked++;
               for (i=0 ; i < MAXCARD ; i++) {
                    to[i]+=from[i];
               }
               msgs.prf(UGETSTUF,countries[Player(who)->country]);
               Send(by);
          }
          RemovePlayer(who,p->table);
          if (vhigh || usrnum < nterms) {
               SaveScore(usrnum);
          }
     }
     else {
          p->popul-=n;
     }
}

/* The player on turn did something: his time starts again.                */
static void
ResetTimer(unsigned table)
{
     tables[table].warns=0;
     tables[table].timer=warntime;
}

/* Puts a missile on its way to a player; 0 if there are too many.         */
static int
AddIncoming(unsigned who,char base,char warhead,unsigned from)
{
     unsigned i;
     struct player *p;

     p=Player(who);
     if (p->nincoming == MAXINC-1) {
          return(0);
     }
     i=p->nincoming;
     p->incoming[i].base=base;
     p->incoming[i].warhead=warhead;
     p->incoming[i].abm=0;
     p->incoming[i].from=from;
     p->nincoming++;
     return(1);
}

/* Lists the missiles on their way that nothing was fired at.              */
static void
ListIncoming(struct player *p)
{
     struct incoming *in;
     char *name;
     int any;
     unsigned i;

     in=p->incoming;
     any=0;
     msgs.prf(INCOMHDR);
     for (i=0 ; i < p->nincoming ; i++,in++) {
          if (in->abm == 0) {
               any=1;
               if (in->from == NOBODY) {
                    name="(Unknown!)";
               }
               else {
                    name=countries[Player(in->from)->country];
               }
               msgs.prf(INCOMLIN,cards[in->base].name,
                        cards[in->warhead].name,name);
          }
     }
     if (any) {
          msgs.prfstr("\r");
     }
     else {
          msgs.prf(ALLINCOK);
     }
}

/* Tells everybody that a player was hit.                                  */
static void
TellHit(unsigned who,unsigned from,unsigned n)
{
     struct player *p;
     struct player *q;
     int save;

     p=Player(who);
     save=usrnum;
     if (from != NOBODY) {
          q=Player(from);
          msgs.prf(NUKEFIRE,countries[p->country],n);
          Send(from);
          usrnum=from;
          msgs.prf(ONUKEHIT,countries[p->country],
                   PickLine(NUKILL,NULL,ANYLINE));
          SendExcept(who);
          msgs.prf(NUKEHIT,countries[q->country],
                   PickLine(NUKILL,NULL,ANYLINE),n);
          Send(who);
          usrnum=save;
     }
     else {
          msgs.prf(ONUKEHIT,countries[p->country],
                   PickLine(NUKILL,NULL,ANYLINE));
          SendOthers();
          msgs.prf(UNKHIT,PickLine(NUKILL,NULL,ANYLINE),n);
          Send(who);
     }
}

/* The sum of n dice.                                                      */
unsigned
Dice(unsigned n,unsigned sides)
{
     unsigned sum=0;

     while (n > 0) {
          sum+=rand()%sides+1;
          n--;
     }
     return(sum);
}

/* 1 in so many percent of the cases.                                      */
int
Chance(unsigned percent)
{
     unsigned n;

     n=rand()%100;
     return(n < percent);
}

/* The missiles on their way to a player arrive.                           */
void
Resolve(unsigned unum)
{
     struct player *p;
     unsigned n;
     struct card *cp;
     int hit;
     unsigned i;

     p=Player(unum);
     if (p->playing) {
          for (i=0 ; i < p->nincoming ; i++) {
               hit=1;
               cp=&cards[p->incoming[i].warhead];
               if (p->incoming[i].abm != 0) {
                    hit=TryIntercept(unum,&p->incoming[i]);
               }
               if (hit) {
                    tables[Player(usrnum)->table].war=warlen;
                    tables[Player(usrnum)->table].hit=1;
                    n=Dice(cp->dice,6);
                    if (p->incoming[i].from != NOBODY
                     && Player(p->incoming[i].from)->playing) {
                         Player(p->incoming[i].from)->killed+=n;
                         Player(p->incoming[i].from)->allkilled+=n;
                    }
                    TellHit(unum,p->incoming[i].from,n);
                    Kill(unum,n,p->incoming[i].from);
                    if (p->popul == 0) {
                         break;
                    }
               }
          }
          setmem(p->incoming,sizeof(p->incoming),0);
          p->nincoming=0;
     }
}

static char article[4]={0};

/* "a" or "an" for a word.                                                 */
static char *
Article(char *word,int capital)
{
     if (*word == 'A' || *word == 'E' || *word == 'I' || *word == 'O'
      || *word == 'U') {
          strcpy(article,"an");
     }
     else {
          strcpy(article,"a");
     }
     if (capital) {
          article[0]=toupper(article[0]);
     }
     return(article);
}

static int odds[]={0,20,40,65,100,100};      /* by difference in level     */

/* Does an ABM stop a missile?                                             */
static int
Intercepts(unsigned missile,unsigned abm)
{
     unsigned diff;
     int percent=70;

     if (missile > abm) {
          diff=missile-abm;
          percent-=odds[diff];
     }
     else {
          diff=abm-missile;
          percent+=odds[diff];
     }
     if (percent <= 0) {
          percent=1;
     }
     return(Chance(percent));
}

/* The ABM meets the missile; 0 if it stops it.                            */
static int
TryIntercept(unsigned who,struct incoming *in)
{
     struct player *p;
     char *base;
     char *abm;
     int ok;

     p=Player(in->from);
     base=cards[in->base].name;
     abm=cards[in->abm].name;
     in=in;                                  /* no effect; it is in the DLL */
     ok=Intercepts(cards[in->base].level,cards[in->abm].level);
     if (ok) {
          msgs.prf(UINTERD,abm,base,countries[p->country]);
          Send(who);
          msgs.prf(OINTERD,base,Article(abm,0),abm,
                   countries[Player(who)->country]);
          Send(in->from);
     }
     else {
          msgs.prf(FAILINTR,Article(abm,1),abm,
                   countries[Player(who)->country],base);
          Send(in->from);
          msgs.prf(NOINTER,abm,base);
          Send(who);
     }
     return(!ok);
}

/* Lists the ABMs by their card numbers.  (not used)                       */
static void
ListDefense(void)
{
     unsigned i;

     msgs.prf(YOURDEF);
     for (i=1 ; i < 7 ; i++) {
          msgs.prf(DEFLIN,i,Player(usrnum)->defs[i],cards[i].name);
     }
     msgs.prfstr("\r");
}

/* Lists the ABMs, the smallest first.                                     */
static void
ListAbms(void)
{
     unsigned card;
     unsigned i;

     msgs.prf(YOURDEF);
     card=FindCardType(ABM,1);
     for (i=0 ; i < 6 ; i++,card--) {
          msgs.prf(DEFLIN,i+1,Player(usrnum)->defs[card],cards[card].name);
     }
     msgs.prfstr("\r");
}

/*--- strings and messages -----------------------------------------------*/

/* Takes the blanks off the end of a string.                               */
static void
TrimRight(char *str)
{
     char *cp;

     cp=strchr(str,0)-1;
     while (cp >= str) {
          if (*cp != ' ') {
               break;
          }
          *cp=0;
          cp--;
     }
}

/* Takes the blanks off the start of a string.                             */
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

static void
TrimText(char *str)
{
     TrimRight(str);
     TrimLeft(str);
}

/* Writes a segment of memory to a file.  (not used)                       */
static void
DumpMemory(char *filnam,unsigned sel)
{
#ifdef GCWINNT
     (void)filnam;
     (void)sel;
#else
     FILE *fp;
     USHORT err;
     DESC desc;

     fp=fopen(filnam,"wb");
     if (fp != NULL) {
          err=DosGetSegDesc(sel,&desc);
          if (err) {
               ;
          }
          fwrite(MK_FP(sel,0),1,(unsigned)desc.size,fp);
          fclose(fp);
     }
#endif
}

/* HELP topic                                                              */
static void
ShowHelp(char *topic)
{
     unsigned len;
     int found;
     unsigned i;

     len=strlen(topic);
     found=0;
     for (i=0 ; i < ntopics ; i++) {
          if (stricmp(topic,topics[i].name) == 0) {
               found=1;
               break;
          }
     }
     if (stricmp(Serial,topic) == 0) {
          msgs.prfstr("\x1b[30m\x1b[s%s\x1b[u\x1b[36m",msgs.rawmsg(ACTCODE));
     }
     if (stricmp(topic,"SYSOP") == 0 && !msgs.hasmkey(GDSYSKEY)) {
          found=0;
     }
     if (found) {
          msgs.prf(topics[i].msgnum);
     }
     else {
          if (len > 0) {
               for (i=0 ; i < ncards ; i++) {
                    if (!(cards[i].flags&NOTDEALT)
                     && strnicmp(topic,cards[i].name,len) == 0) {
                         found=1;
                         break;
                    }
               }
          }
          if (found) {
               msgs.prf(cards[i].helpmsg,cards[i].name);
               msgs.prf(DEFCOLOR);
          }
          else {
               msgs.prf(HLPHELP,VERSION);
          }
     }
}

/*--- propaganda and immigration -----------------------------------------*/

static int
PlayPropaganda(int card)
{
     struct card *cp;
     unsigned who;

     cp=&cards[card];
     if (cp->level != 3 && tables[Player(usrnum)->table].war) {
          msgs.prf(PERSNOGO);
          return(0);
     }
     msgs.prf(PERSGOOD);
     who=AskCountry(PERSHELP);
     if (who != NOTHING) {
          Persuade(card,who);
     }
     return(1);
}

/* Some of a player's people move to the user's country.                   */
void
Persuade(int card,unsigned who)
{
     struct player *p;
     struct card *cp;
     unsigned n;

     cp=&cards[card];
     p=Player(who);
     n=Dice(cp->dice,6);
     Player(usrnum)->popul+=n;
     switch (cp->level) {
     case 1:
          msgs.prfrnd(cp->msgnum,countries[p->country],n,
                      countries[Player(usrnum)->country]);
          break;
     case 2:
          msgs.prfrnd(cp->msgnum,countries[Player(usrnum)->country],n,
                      countries[p->country]);
          break;
     case 3:
          msgs.prfrnd(cp->msgnum,countries[Player(usrnum)->country],
                      countries[p->country],n);
          break;
     }
     SendTable(Player(usrnum)->table,NOBODY);
     Kill(who,n,usrnum);
}

static int
PlayImmigration(int card)
{
     struct card *cp;

     cp=&cards[card];
     msgs.prfrnd(cp->msgnum,countries[Player(usrnum)->country]);
     SendTable(Player(usrnum)->table,NOBODY);
     Player(usrnum)->popul+=Dice(cp->dice,6);
     return(1);
}

/* COUNTRY name: choose a country before the game                          */
static int
CmdCountry(char *text,int)
{
     unsigned which;
     unsigned len;
     unsigned n;
     unsigned i;

     n=0;
     len=strlen(text);
     if (tables[Player(usrnum)->table].inuse) {
          msgs.prf(ALRPLAY);
     }
     else if (*text == 0 || *text == '?') {
          msgs.prf(UCHOOSEH);
          for (i=0 ; i < COUNTRIES ; i++) {
               if (!tables[Player(usrnum)->table].taken[i]) {
                    n++;
                    msgs.prfstr("%-16s  ",countries[i]);
                    if ((n&3) == 0) {
                         msgs.prfstr("\r");
                    }
               }
          }
          if (n == 0) {
               msgs.prfstr("(All countries are taken!)\r");
          }
          else if ((n&3) != 0) {
               msgs.prfstr("\r");
          }
          msgs.prf(UCHOOSET);
     }
     else {
          for (i=0 ; i < COUNTRIES ; i++) {
               if (strnicmp(text,countries[i],len) == 0) {
                    n++;
                    which=i;
               }
          }
          switch (n) {
          case 0:
               msgs.prf(WHATCOU);
               break;
          case 1:
               if (tables[Player(usrnum)->table].taken[which]) {
                    if (Player(usrnum)->country == which) {
                         msgs.prf(ALRGOTU);
                    }
                    else {
                         msgs.prf(ALRGOT);
                    }
               }
               else {
                    if (Player(usrnum)->country != NOCOUNTRY) {
                         tables[Player(usrnum)->table].
                              taken[Player(usrnum)->country]=0;
                    }
                    msgs.prf(YOUGOT,countries[which]);
                    tables[Player(usrnum)->table].taken[which]=1;
                    Player(usrnum)->country=which;
               }
               break;
          default:
               msgs.prf(COAMBI);
               break;
          }
     }
     return(1);
}

/*--- bombers ------------------------------------------------------------*/

/* Has the player a jet fighter?  use: it is used up.                      */
static int
TakeJet(unsigned who,int use)
{
     char *defs;
     int found;
     unsigned i;

     defs=Player(who)->defs;
     found=0;
     for (i=0 ; i < MAXCARD ; i++) {
          if (cards[i].type == JET && defs[i] > 0) {
               if (use) {
                    defs[i]--;
               }
               found=1;
          }
     }
     return(found);
}

/* A bomber flies to a player and drops its warhead, unless a jet stops    */
/* it before that; it can also be stopped on the way back.                 */
void
BombRun(unsigned unum,unsigned who,int card)
{
     int drop=1;
     int jet=0;
     struct card *cp;
     unsigned n;

     cp=&cards[card];
     msgs.prf(YOUBOMB);
     Send(who);
     if (TakeJet(who,0)) {
          jet=1;
          msgs.prf(JETGO);
          Send(who);
          if (Chance(75)) {
               msgs.prf(JETGOOD);
               Send(who);
               msgs.prf(JETINTR,countries[Player(who)->country]);
               Send(unum);
               Player(unum)->card=0;
               Player(unum)->bombturns=0;
               drop=0;
          }
     }
     if (drop) {
          tables[Player(usrnum)->table].war=warlen;
          tables[Player(usrnum)->table].hit=1;
          n=Dice(cp->dice,6);
          Player(unum)->killed+=n;
          Player(unum)->allkilled+=n;
          TellHit(who,unum,n);
          Kill(who,n,unum);
          if (Player(who)->popul == 0) {
               return;
          }
          if (jet && Chance(50)) {
               msgs.prf(JETGOOD);
               Send(who);
               msgs.prf(JETINTR,countries[Player(who)->country]);
               Send(unum);
               Player(unum)->card=0;
               Player(unum)->bombturns=0;
          }
     }
     if (jet) {
          TakeJet(who,1);
          if (Player(unum)->card != 0) {
               msgs.prf(JETINTF,countries[Player(who)->country]);
               Send(unum);
               msgs.prf(UJETF);
               Send(who);
          }
     }
}

static char *
EndOfLine(char *cp)
{
     while (*cp != 0 && *cp != '\r' && *cp != '\n') {
          cp++;
     }
     return(cp);
}

static char linebuf[100]={0};                /* line from PickLine()       */

/* One line of a message, whose first line is not counted.  ANYLINE: any   */
/* of them.  arg: for the "%s" in it, or NULL.                             */
char *
PickLine(int msgnum,char *arg,unsigned n)
{
     char *text;
     char *cp;
     unsigned i;

     text=msgs.rawmsg(msgnum);
     i=0;
     cp=text;
     cp=strchr(text,'\n');
     if (cp == NULL) {
          return(spr("Empty msg #%u!",msgnum));
     }
     cp++;
     while (*cp != 0) {
          if (*cp == '\r' || *cp == '\n') {
               i++;
          }
          cp++;
     }
     cp=strchr(text,'\n')+1;
     if (n == ANYLINE) {
          n=rand()%i;
     }
     for (i=0 ; i < n ; i++) {
          cp=EndOfLine(cp)+1;
     }
     i=0;
     while (cp[i] != '\r' && cp[i] != '\n' && cp[i] != 0) {
          i++;
     }
     cp[i]=0;
     if (arg != NULL) {
          sprintf(linebuf,cp,arg);
     }
     else {
          strcpy(linebuf,cp);
     }
     return(linebuf);
}

/* Reads the names of the countries.                                       */
static void
LoadCountries(void)
{
     unsigned i;

     countries=(char **)alcmem(COUNTRIES*sizeof(char *));
     for (i=0 ; i < COUNTRIES ; i++) {
          countries[i]=alcdup(PickLine(CTRIES,NULL,i));
     }
}

/*--- defending ----------------------------------------------------------*/

/* Asks which ABM to fire at a missile; 1 if the user does not want to go  */
/* on.                                                                     */
static int
DefendOne(unsigned n)
{
     int done=0;
     unsigned card;
     struct incoming *in;
     char *name;

     in=&Player(usrnum)->incoming[n];
     if (in->from == NOBODY) {
          name="(Unknown!)";
     }
     else {
          name=countries[Player(in->from)->country];
     }
     while (!done) {
          msgs.prf(ONEMISL,cards[in->base].name,cards[in->warhead].name,
                   name);
          msgs.prf(DEFPROM);
          GetLine();
          if (!Player(usrnum)->playing) {
               return(1);
          }
          if (stricmp(input,"X") == 0) {
               return(1);
          }
          if (stricmp(input,"0") == 0) {
               break;
          }
          if (stricmp(input,"?") == 0 || stricmp(input,"help") == 0) {
               msgs.prf(ONEMISL,cards[in->base].name,
                        cards[in->warhead].name,name);
               ListAbms();
          }
          else {
               card=7-atoi(input);
               if (card >= 1 && card < 7) {
                    if (Player(usrnum)->defs[card] == 0) {
                         msgs.prf(NUNLEFT);
                    }
                    else {
                         ResetTimer(Player(usrnum)->table);
                         msgs.prf(ANTIOK,cards[card].name);
                         in->abm=card;
                         Player(usrnum)->defs[card]--;
                         break;
                    }
               }
               else {
                    msgs.prf(OUTRANG,7);
               }
          }
     }
     return(0);
}

/* How many ABMs are among these defenses?                                 */
static unsigned
CountAbms(char *defs)
{
     unsigned n=0;
     unsigned i;

     for (i=0 ; i < ncards ; i++) {
          if (cards[i].type == ABM) {
               n+=defs[i];
          }
     }
     return(n);
}

/* Asks for each missile that nothing was fired at.                        */
static void
DefendAll(void)
{
     unsigned n;
     int stop=0;
     unsigned i;

     for (i=0 ; i < Player(usrnum)->nincoming ; i++) {
          if (Player(usrnum)->incoming[i].abm == 0) {
               n=CountAbms(Player(usrnum)->defs);
               if (n == 0) {
                    msgs.prf(NOANTIS);
                    break;
               }
               stop=DefendOne(i);
               if (!Player(usrnum)->playing) {
                    return;
               }
               msgs.prfstr("\n");
          }
          if (stop) {
               break;
          }
     }
     msgs.prf(ANTIDONE);
}

/* INCOMING: fire at the missiles on their way                             */
static int
CmdIncoming(char *,int)
{
     if (CheckTurn(1)) {
          if (Player(usrnum)->nincoming > 0) {
               ListAbms();
               DefendAll();
          }
          else {
               msgs.prf(NOINCOM);
          }
     }
     return(1);
}

/*--- two commands of the Sysop ------------------------------------------*/

/* NUKE player: fifteen big missiles                                       */
static int
CmdNuke(char *text,int)
{
     char base;
     char warhead;
     unsigned from;
     int found=0;
     unsigned i;
     unsigned n;

     base=FindCardType(MISSILE,6);
     warhead=FindCardType(WARHEAD,6);
     if (!msgs.hasmkey(GDSYSKEY)) {
          return(0);
     }
     if (*text == 0) {
          msgs.prf(NUKEHOW);
     }
     else {
          *text=toupper(*text);
          for (i=0 ; i < nplayers ; i++) {
               if (AtTable(i,Player(usrnum)->table) && Player(i)->playing
                && stricmp(Player(i)->name,text) == 0) {
                    found=1;
                    break;
               }
          }
          if (found) {
               if (Player(usrnum)->playing) {
                    from=usrnum;
               }
               else {
                    from=NOBODY;
               }
               for (n=0 ; n < 15 ; n++) {
                    AddIncoming(i,base,warhead,from);
               }
               msgs.prf(SYSNUKD,Player(i)->name);
          }
          else {
               msgs.prf(NUKEWHO);
          }
     }
     return(1);
}

/* PICK player: whom the virtual players shoot at; "." for nobody          */
static int
CmdPick(char *text,int)
{
     char *name;
     int found=0;
     unsigned i;

     name="(Nobody)";
     if (tables[Player(usrnum)->table].target != NOBODY
      && Player(tables[Player(usrnum)->table].target)->playing) {
          name=Player(tables[Player(usrnum)->table].target)->name;
     }
     if (!msgs.hasmkey(GDSYSKEY)) {
          return(0);
     }
     if (*text == 0) {
          msgs.prf(PICKHOW,name);
     }
     else {
          *text=toupper(*text);
          for (i=0 ; i < nplayers ; i++) {
               if (AtTable(i,Player(usrnum)->table) && Player(i)->playing
                && stricmp(Player(i)->name,text) == 0) {
                    found=1;
                    break;
               }
          }
          if (found) {
               msgs.prf(SYSPIKD,Player(i)->name);
               tables[Player(usrnum)->table].target=i;
          }
          else if (*text == '.') {
               tables[Player(usrnum)->table].target=NOBODY;
               msgs.prf(PICKOFF);
          }
          else {
               msgs.prf(NUKEWHO);
          }
     }
     return(1);
}

static int
PlayBomber(int card)
{
     struct card *cp;

     cp=&cards[card];
     TellPlayed(cp);
     Player(usrnum)->card=card;
     Player(usrnum)->base=0;
     msgs.prf(BOMBRPLY,cp->name);
     Send(usrnum);
     Player(usrnum)->bombturns=5;
     return(1);
}

/*--- the Special card ---------------------------------------------------*/

static int
PlaySpecial(int)
{
     SecretWeapon(NOBODY);
     return(1);
}

static int allweights=0;                     /* sum of the weights         */

/* One of the things a Special card can do.  who: the target, or NOBODY    */
/* to ask for one.                                                         */
void
SecretWeapon(unsigned who)
{
     int n;
     unsigned i;

     if (allweights == 0) {
          for (i=0 ; i < nsecrets ; i++) {
               allweights+=secrets[i].weight;
          }
     }
     n=rand()%allweights;
     for (i=0 ; i < nsecrets ; i++) {
          n-=secrets[i].weight;
          if (n <= 0) {
               break;
          }
     }
     if (secrets[i].target) {
          if (who == NOBODY) {
               msgs.prf(SECACQ);
               who=AskCountry(SECHELP);
               if (who == NOTHING) {
                    return;
               }
          }
     }
     else {
          who=NOBODY;
     }
     (*secrets[i].rouptr)(who);
}

/* Gives a virtual player the country he likes, if it is free.             */
static void
VirtualCountry(unsigned n)
{
     char *name;
     int found;
     unsigned table;
     unsigned i;

     name=vcountry[n];
     found=0;
     table=Player(n+nterms)->table;
     for (i=0 ; i < COUNTRIES ; i++) {
          if (stricmp(name,countries[i]) == 0) {
               found=1;
               break;
          }
     }
     if (found && !tables[table].taken[i] && !Player(n+nterms)->playing) {
          tables[table].taken[i]=1;
          Player(n+nterms)->country=i;
     }
}

/* The Special card does nothing.                                          */
static void
SecretLose(unsigned)
{
     msgs.prfrnd(LOSEC,countries[Player(usrnum)->country]);
     SendTable(Player(usrnum)->table,NOBODY);
}

/* The biggest missile, for the user or for another player.                */
static void
SecretMissile(unsigned who)
{
     int card;
     int save;

     card=FindCardType(MISSILE,6);
     if (who == NOBODY) {
          msgs.prf(UGET6);
          Send(usrnum);
          msgs.prf(OGET6,countries[Player(usrnum)->country]);
          SendOthers();
          who=usrnum;
     }
     else {
          msgs.prf(UGIVE6,countries[Player(who)->country]);
          Send(usrnum);
          save=usrnum;
          usrnum=who;
          msgs.prf(OGET6,countries[Player(who)->country]);
          SendOthers();
          usrnum=save;
          msgs.prf(UOGET6,countries[Player(save)->country]);
          Send(who);
     }
     Player(who)->card=card;
     Player(who)->bombturns=0;
}

/* The biggest ABM, for the user or for another player.                    */
static void
SecretAegis(unsigned who)
{
     int card;
     int save;

     card=FindCardType(ABM,6);
     if (who == NOBODY) {
          msgs.prf(UGETAE);
          Send(usrnum);
          msgs.prf(OGETAE,countries[Player(usrnum)->country]);
          SendOthers();
          who=usrnum;
     }
     else {
          msgs.prf(UGIVEAE,countries[Player(who)->country]);
          Send(usrnum);
          save=usrnum;
          usrnum=who;
          msgs.prf(OGETAE,countries[Player(who)->country]);
          SendOthers();
          usrnum=save;
          msgs.prf(UOGETAE,countries[Player(save)->country]);
          Send(who);
     }
     Player(who)->defs[card]++;
}

/* A revolt: part of the population dies.                                  */
static void
SecretRevolt(unsigned who)
{
     unsigned n;
     unsigned by;

     n=Dice(2,6);
     by=who;
     if (who == NOBODY) {
          who=usrnum;
          by=NOBODY;
     }
     msgs.prfrnd(RPOPD,countries[Player(who)->country],n);
     SendTable(Player(usrnum)->table,NOBODY);
     Kill(who,n,by);
}

/* SCORE: the totals of the user                                           */
static int
CmdScore(char *,int)
{
     msgs.prf(SCORE,RankName(Player(usrnum)->allkilled),
              NumText(Player(usrnum)->allkilled),Player(usrnum)->nuked,
              Player(usrnum)->overkills,Player(usrnum)->wins);
     Send(usrnum);
     return(1);
}

/*--- the menu -----------------------------------------------------------*/

/* The user picked the module.                                             */
void
Game::Main()
{
     int done=0;

     bgncnc();
     cncchr();
     msgs.prf(GDTOP);
     Player(usrnum)->table=NOTABLE;
     while (!done) {
          msgs.prf(GDTPRO);
          NextCommand();
          switch (cncchr()) {
          case 0:
               break;
          case 'P':
               PlayGame();
               cncall();
               msgs.prf(GDTOP);
               break;
          case 'I':
               ShowPages(GDINTR);
               msgs.prf(GDTOP);
               break;
          case 'H':
               HighScores();
               break;
          case 'X':
               done=1;
               break;
          case '?':
               msgs.prf(GDTOP);
               break;
          default:
               msgs.prf(GDTHUH);
               msgs.prf(GDTOP);
               break;
          }
     }
     msgs.prf(GDEXIT);
     msgs.flush(usrnum);
     ExitModule();
}

/* Shows messages page by page, until one does not end with "!".           */
static void
ShowPages(int msgnum)
{
     char *text;
     char *cp;
     int more=1;

     while (more) {
          text=msgs.getmsg(msgnum);
          cp=text;
          while (*cp != 0) {
               cp++;
          }
          cp--;
          if (*cp == '!') {
               more=1;
               *cp=0;
          }
          else {
               more=0;
          }
          msgs.prfstr(text);
          if (more) {
               msgs.prf(MULTIBR);
               LineInput();
               if (toupper(input[0]) == 'X') {
                    break;
               }
               msgnum++;
          }
     }
     input[0]=0;
}

/*--- spies --------------------------------------------------------------*/

/* Has the player this defense?  use: it is used up.                       */
static int
HasDefense(unsigned who,int type,int use)
{
     unsigned card;

     card=FindCardType(type,0);
     if (card != 0 && Player(who)->defs[card] > 0) {
          if (use) {
               Player(who)->defs[card]--;
          }
          return(1);
     }
     return(0);
}

static int spychance=75;                     /* % of spies that are caught */

/* A counterspy may be waiting for the spy; 0 if he stops him.             */
static int
Counterspy(unsigned who,char *reason,int *caught)
{
     if (HasDefense(who,COUNTERSP,1)) {
          *caught=1;
          if (Chance(spychance)) {
               msgs.prf(SPYINTR,countries[Player(usrnum)->country],reason);
               Send(who);
               msgs.prf(USPYINT,countries[Player(who)->country]);
               return(0);
          }
          msgs.prf(FAILINT,countries[Player(usrnum)->country]);
          Send(who);
          msgs.prf(UFAILINT,countries[Player(who)->country]);
          Send(usrnum);
     }
     else {
          *caught=0;
          msgs.prf(SPYOK,countries[Player(who)->country]);
     }
     return(1);
}

/* The name of any of a player's defenses, or NULL.  use: it is used up.   */
static char *
RandomDefense(unsigned who,int use)
{
     char *defs;
     int n=0;
     unsigned i;

     defs=Player(who)->defs;
     for (i=0 ; i < MAXCARD ; i++) {
          n+=defs[i];
     }
     if (n == 0) {
          return(NULL);
     }
     n=rand()%n;
     for (i=0 ; i < MAXCARD ; i++) {
          if (defs[i] > 0) {
               n-=defs[i];
               if (n <= 0) {
                    break;
               }
          }
     }
     if (use) {
          defs[i]--;
     }
     return(cards[i].name);
}

/* How many defenses has a player?                                         */
static unsigned
CountDefenses(unsigned who)
{
     char *defs;
     unsigned n;
     unsigned i;

     defs=Player(who)->defs;
     n=0;
     for (i=0 ; i < MAXCARD ; i++) {
          n+=defs[i];
     }
     return(n);
}

static int
PlaySpy(int)
{
     unsigned mode;
     unsigned who;
     int ready=0;

     ResetTimer(Player(usrnum)->table);
     msgs.prf(SPYMODE);
     while (!ready) {
          msgs.prf(SPYMODEP);
          LineInput();
          if (gone) {
               return(0);
          }
          switch (toupper(input[0])) {
          case '1':
          case '2':
          case '3':
          case '4':
               mode=input[0]-'1';
               ready=1;
          case 0:
               break;
          case '?':
               msgs.prf(SPYMODE);
               break;
          case 'X':
               return(0);
          default:
               msgs.prf(SPYHUH);
               msgs.prf(SPYMODE);
               break;
          }
     }
     msgs.prf(SPYACQ);
     who=AskCountry(SPYACQH);
     if (who == NOTHING) {
          return(0);
     }
     SpyOn(who,mode);
     return(1);
}

static char *spyreason[]={                   /* what a spy tries to do     */
     "gain information about our population",
     "get specifications about our defensive weapons",
     "sabotage our defensive arsenal",
     "sabotage our active offense"
};

/* Sends a spy to a player.                                                */
void
SpyOn(unsigned who,unsigned mode)
{
     int caught=0;
     char *name;
     unsigned n;

     if (Counterspy(who,spyreason[mode],&caught)) {
          msgs.prf(SPYREP);
          Send(usrnum);
          switch (mode) {
          case 0:
               msgs.prf(SPYMODE1,Player(who)->popul);
               break;
          case 1:
               n=CountDefenses(who);
               msgs.prf(SPYMODE2,n);
               if (n > 0) {
                    name=RandomDefense(who,0);
                    msgs.prf(SPYONED,name);
               }
               break;
          case 2:
               name=RandomDefense(who,1);
               if (name != NULL) {
                    caught=1;
                    msgs.prf(SPYSABU,Article(name,1),name);
                    Send(who);
                    msgs.prf(SPYMODE3,name);
               }
               else {
                    msgs.prf(SPYNOD);
               }
               break;
          case 3:
               if (Player(who)->card == 0) {
                    msgs.prf(SPYNOA);
               }
               else {
                    caught=1;
                    msgs.prf(SPYSABA,cards[Player(who)->card].name);
                    Send(who);
                    msgs.prf(SPYBOOM,countries[Player(who)->country],
                             cards[Player(who)->card].name);
                    SendExcept(who);
                    msgs.prf(SPYMODE4,cards[Player(who)->card].name);
                    Player(who)->card=0;
                    Player(who)->bombturns=0;
               }
               break;
          }
          msgs.prfstr("\r");
     }
     Send(usrnum);
     if (!caught) {
          who=NOBODY;
     }
     msgs.prf(OTHDEFN,countries[Player(usrnum)->country]);
     SendExcept(who);
}

/*--- more commands ------------------------------------------------------*/

/* POPSCAN (Sysop): the population of all players                          */
static int
CmdPopscan(char *,int)
{
     int any=0;
     unsigned i;

     if (!msgs.hasmkey(GDSYSKEY)) {
          return(0);
     }
     msgs.prf(PSCHDR);
     for (i=0 ; i < nplayers ; i++) {
          if (AtTable(i,Player(usrnum)->table) && Player(i)->playing) {
               any=1;
               msgs.prf(PSCHLIN,Player(i)->name,Player(i)->popul);
          }
     }
     if (!any) {
          msgs.prf(NOGAME);
     }
     msgs.prfstr("\r");
     return(1);
}

/* DEFEND player (Sysop): lots of defenses                                 */
static int
CmdDefend(char *text,int)
{
     int found=0;
     unsigned i;

     if (!msgs.hasmkey(GDSYSKEY)) {
          return(0);
     }
     if (*text == 0) {
          msgs.prf(DEFEHOW);
     }
     else {
          *text=toupper(*text);
          for (i=0 ; i < nplayers ; i++) {
               if (AtTable(i,Player(usrnum)->table) && Player(i)->playing
                && stricmp(Player(i)->name,text) == 0) {
                    found=1;
                    break;
               }
          }
          if (found) {
               unsigned card;

               msgs.prf(SYSDEFD,Player(i)->name);
               Player(i)->popul=275;
               card=FindCardType(ABM,6);
               Player(i)->defs[card]=50;
               card=FindCardType(JET,0);
               Player(i)->defs[card]=50;
               card=FindCardType(COUNTERSP,0);
               Player(i)->defs[card]=50;
          }
          else {
               msgs.prf(NUKEWHO);
          }
     }
     return(1);
}

/* TURN: whose turn it is                                                  */
static int
CmdTurn(char *,int)
{
     struct player *p;

     if (tables[Player(usrnum)->table].inuse) {
          p=Player(tables[Player(usrnum)->table].turn);
          if (p->card == 0) {
               msgs.prf(TURNNOC,p->name);
          }
          else {
               msgs.prf(CURTURN,p->name,cards[p->card].name);
          }
     }
     else {
          msgs.prf(NOTURN);
     }
     return(1);
}

/* ERASE player (Sysop): clear his totals                                  */
static int
CmdErase(char *text,int)
{
     int playing=0;
     int here=0;
     struct score rec;
     unsigned i;

     if (!msgs.hasmkey(GDSYSKEY)) {
          return(0);
     }
     if (*text == 0) {
          msgs.prf(ERASHOW);
     }
     else {
          *text=toupper(*text);
          if (scores.get_eq(&rec,text,0)) {
               for (i=0 ; i < nplayers ; i++) {
                    if (IsHere(i)
                     && stricmp(Player(i)->name,rec.userid) == 0) {
                         here=1;
                         if (Player(i)->playing) {
                              playing=1;
                         }
                         break;
                    }
               }
               if (playing) {
                    msgs.prf(NOERASE);
               }
               else {
                    if (here) {
                         Player(i)->allkilled=0L;
                         Player(i)->nuked=0L;
                         Player(i)->wins=0L;
                         Player(i)->overkills=0L;
                         SaveScore(i);
                    }
                    else {
                         scores.remove();
                    }
                    msgs.prf(SYSERAD,rec.userid);
               }
          }
          else {
               msgs.prf(ERASWHO);
          }
     }
     return(1);
}

/* Is the first word of the text this command?                             */
static int
MatchCommand(char *text,char *name)
{
     unsigned len;
     char *cp;
     int ok=0;
     unsigned n;

     n=0;
     len=strlen(name);
     cp=text;
     while (*cp != 0 && *cp != ' ') {
          cp++;
          n++;
     }
     if (n >= len && strnicmp(text,name,n) == 0) {
          ok=1;
     }
     return(ok);
}

static char *
EndOfLine2(char *cp)
{
     while (*cp != '\r' && *cp != '\n' && *cp != 0) {
          cp++;
     }
     return(cp);
}

/*--- actions ------------------------------------------------------------*/

static char colorbuf1[50]={0};
static char colorbuf2[50]={0};
static char *colorbuf=colorbuf1;             /* the one used last          */

/* A name in color.  Two of them can be in use at the same time.           */
static char *
ColorName(char *name)
{
     if (colorbuf == colorbuf1) {
          colorbuf=colorbuf2;
     }
     else {
          colorbuf=colorbuf1;
     }
     sprintf(colorbuf,"\x1b[36m%s\x1b[32m",name);
     return(colorbuf);
}

/* Reads the action words, and counts the texts each of them has.          */
static void
LoadActions(void)
{
     char *cp;
     char *end;
     unsigned i;

     nactions=msgs.numopt(ACTCOUNT,1,100);
     actions=(char **)alcmem(nactions*sizeof(char *));
     actcounts=(unsigned *)alcmem(nactions*sizeof(unsigned));
     for (i=0 ; i < nactions ; i++) {
          cp=msgs.rawmsg(ACT1+i);
          cp=EndOfLine2(cp);
          if (*cp != 0) {
               cp++;
          }
          if (*cp == 0) {
               catastro("INVALID ACTION FORMAT, MSG: %u",ACT1+i);
          }
          end=EndOfLine2(cp);
          *end=0;
          actions[i]=alcdup(cp);
          actcounts[i]=0;
          end=EndOfLine2(end+1);
          end=EndOfLine2(end+1)+1;
          for (;;) {
               end=EndOfLine2(end);
               if (*end == 0) {
                    break;
               }
               actcounts[i]++;
               end++;
          }
     }
}

/* ACTIONS: the action words                                               */
static int
CmdActions(char *,int)
{
     unsigned i;

     msgs.prf(ACTLIST);
     for (i=0 ; i < nactions ; i++) {
          msgs.prfstr("  %-16s",actions[i]);
          if (((i+1)&3) == 0) {
               msgs.prfstr("\r");
          }
     }
     if (((i+1)&3) != 0) {
          msgs.prfstr("\r");
     }
     return(1);
}

/* The card with this name, or NOTHING.                                    */
static int
FindAnyCard(char *name)
{
     unsigned card=NOTHING;
     unsigned len;
     int any;
     unsigned i;

     len=strlen(name);
     any=0;
     for (i=0 ; i < ncards ; i++) {
          if (strnicmp(name,cards[i].name,len) == 0) {
               if (any) {
                    card=NOTHING;
                    any=1;
                    msgs.prf(AMBICARD);
                    break;
               }
               any=1;
               card=i;
          }
     }
     if (!any) {
          msgs.prf(NOSYCARD);
     }
     return(card);
}

/* MAKE card (Sysop): one more card for himself                            */
static int
CmdMake(char *text,int)
{
     unsigned card;

     if (!msgs.hasmkey(GDSYSKEY)) {
          return(0);
     }
     if (CheckTurn(0)) {
          if (*text == 0) {
               msgs.prf(HOWMAKE);
          }
          else {
               card=FindAnyCard(text);
               if (card != NOTHING) {
                    msgs.prf(MADEOK,cards[card].name);
                    Player(usrnum)->cards[card]++;
               }
          }
     }
     return(1);
}

/* The line is no command: an action, a whisper, or talk for the table.    */
void
Talk(void)
{
     int done=0;

     if (Invisible(usrnum) && input[0] != '/') {
          msgs.prf(UINVISO);
     }
     else {
          if (MayPlay(usrnum)) {
               done=ActionCommand();
          }
          if (!done) {
               if (MayPlay(usrnum)) {
                    if (input[0] != '/') {
                         msgs.prf(OTALKED,Player(usrnum)->name,input);
                         SendOthers();
                         msgs.prf(UTALKED);
                    }
                    else {
                         Whisper();
                    }
               }
               else {
                    msgs.prf(UNOAXS);
               }
          }
     }
}
