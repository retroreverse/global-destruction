/***************************************************************************
 *                                                                         *
 *   GD.H                                                                  *
 *                                                                         *
 *   The structures, tables and routines that the two game files,          *
 *   HVSGD.CPP and PLAYERS.CPP, and the activation check share.            *
 *                                                                         *
 **************************************************************************/

#ifndef GD_H
#define GD_H

#include "hvslib.h"
#include "hvsgd.h"                 /* message numbers, made from HVSGD.MSG */

#define VERSION   "1.02"

#define MAXCARD   32               /* room for kinds of cards              */
#define COUNTRIES 16               /* countries at a table                 */
#define VIRTUALS  5                /* virtual (computer) players           */
#define MAXINC    30               /* room for incoming missiles           */
#define HANDSIZE  25               /* cards dealt at the start             */

#define NOCOUNTRY 999              /* "no country yet"                     */
#define NOTABLE   2000             /* "in the menu, at no table"           */
#define NOBODY    5000             /* "no player"; also: from the Sysop    */
#define NOTHING   999              /* "no choice made"                     */
#define ANYLINE   1000             /* PickLine(): any line of the message  */

/* the kinds of cards                                                      */
#define MISSILE   1
#define WARHEAD   2
#define ABM       3
#define BOMBER    4
#define JET       5
#define MIGRATION 6
#define PROPAGAND 7
#define SPECIAL   8
#define COUNTERSP 9
#define SPY       10
#define MIRV      11

/* Several routines test at their end whether they have done something and
   then do nothing about it: what stood there (a debugging macro?) is not
   known.                                                                  */
#define NOTRACE(done)    if ((done) == 0) { ; }

#define NOTDEALT  1                /* struct card flag: not in the deck    */

struct card {                      /* one kind of card                     */
     char *name;                   /*   its name                           */
     int helpmsg;                  /*   message that explains it           */
     int type;                     /*   MISSILE ... MIRV                   */
     unsigned count;               /*   how many are in the deck           */
     unsigned level;               /*   roman number behind the name       */
     unsigned dice;                /*   dice to throw for its effect       */
     int spare;                    /*   0-50 in the table, never read      */
     int flags;                    /*   NOTDEALT                           */
     int (*play)(int card);        /*   who plays it                       */
     int msgnum;                   /*   first of its random messages       */
};

struct incoming {                  /* a missile on its way                 */
     char base;                    /*   card that carries it               */
     char warhead;                 /*   card of the warhead                */
     char abm;                     /*   card fired at it, or 0             */
     unsigned from;                /*   who fired it, or NOBODY            */
};

struct player {                    /* a player, real or virtual            */
     char *name;                   /*   User-ID                            */
     int table;                    /*   table, or NOTABLE                  */
     int playing;                  /*   takes part in the game             */
     int country;                  /*   country, or NOCOUNTRY              */
     char letter;                  /*   A, B, C ...                        */
     unsigned popul;               /*   population left (millions)         */
     unsigned killed;              /*   killed in this game (millions)     */
     char card;                    /*   active card, or 0                  */
     char base;                    /*   card under the active one          */
     char cards[MAXCARD];          /*   the stockpile, by kind             */
     char defs[MAXCARD];           /*   the defenses, by kind              */
     char bombturns;               /*   turns the bomber can still fly     */
     unsigned nincoming;           /*   missiles on their way to him       */
     struct incoming incoming[MAXINC];
     unsigned long allkilled;      /*   totals of all games: killed,       */
     unsigned long nuked;          /*     countries destroyed,             */
     unsigned long wins;           /*     games won,                       */
     unsigned long overkills;      /*     countries overkilled             */
};

struct table {                     /* a table                              */
     int inuse;                    /*   a game is going on                 */
     unsigned nplayers;            /*   players still in it                */
     int spare1;                   /*   not used                           */
     unsigned turn;                /*   whose turn it is                   */
     unsigned warns;               /*   warnings he has had                */
     int spare2;                   /*   cleared at each turn, never read   */
     unsigned timer;               /*   ticks until the next one           */
     int spare3;                   /*   not used                           */
     char *deck;                   /*   the cards, 0 = dealt               */
     char taken[COUNTRIES];        /*   countries in use                   */
     unsigned war;                 /*   rounds the war still lasts         */
     int hit;                      /*   somebody was hit in this round     */
     unsigned target;              /*   whom the virtual players pick      */
};

#ifdef GCWINNT
#pragma pack(push, 1)
#endif
struct score {                     /* a record of HVSGD.DAT                */
     char userid[UIDSIZ];
     unsigned long allkilled;
     unsigned long nuked;
     unsigned long wins;
     unsigned long overkills;
};
#ifdef GCWINNT
#pragma pack(pop)
#endif

/*--- HVSGD.CPP ----------------------------------------------------------*/

extern struct card cards[];        /* the kinds of cards                   */
extern char **countries;           /* names of the countries               */
extern struct table *tables;       /* the tables                           */
extern struct player *virtuals;    /* the virtual players                  */
extern unsigned nplayers;          /* lines + virtual players              */
extern unsigned virkick;           /* seconds between two virtual turns    */
extern int gone;                   /* the player on turn has lost          */
extern msgfile msgs;               /* HVSGD.MCV                            */
extern btfile scores;              /* HVSGD.DAT                            */

int AddDefense(int card);
int AtTable(unsigned unum,int table);
void BombRun(unsigned unum,unsigned who,int card);
int Chance(unsigned percent);
unsigned Dice(unsigned n,unsigned sides);
int Launch(unsigned who,unsigned n);
void NextTurn(unsigned table);
void Persuade(int card,unsigned who);
char *PickLine(int msgnum,char *arg,unsigned n);
struct player *Player(unsigned unum);
void Resolve(unsigned unum);
void SecretWeapon(unsigned who);
void SendOthers(void);
void SendTable(int table,unsigned unum);
void ShowPrompts(void);
void SpyOn(unsigned who,unsigned mode);
void Talk(void);
void TellPlayed(struct card *cp);

/*--- PLAYERS.CPP --------------------------------------------------------*/

int CmdHigh(char *text,int arg);
int FindCardType(int type,unsigned level);
void HighScores(void);
void InsertScore(unsigned unum);
int LoadScore(unsigned unum);
char *NumText(unsigned long millions);
char *RankName(unsigned long millions);
void SaveScore(unsigned unum);
void SaveVirtuals(void);
void VirtualTick(void);

/*--- PROKEY.CPP ---------------------------------------------------------*/

extern int ActDiff;
extern char Serial[];

void CheckReg(char *acttxt);
int OtherHasKey(char *lock,int unum);

#endif
