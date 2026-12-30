/***************************************************************************
 *                                                                         *
 *   PLAYERS.CPP                                                           *
 *                                                                         *
 *   The virtual players: every few seconds each of them that is on turn   *
 *   picks a target and plays a card.  Also here: the totals of the        *
 *   players in HVSGD.DAT, the high scores and the ranks.                  *
 *                                                                         *
 **************************************************************************/

#include "gd.h"

static unsigned long limits[]={              /* millions killed for a rank */
     100000L, 40000L, 28000L, 24000L, 20000L, 16000L, 13000L, 10000L,
     7400L, 7000L, 5000L, 4000L, 3000L, 1800L, 1200L, 700L, 300L, 100L, 0L
};
static char *ranks[]={                       /* the ranks                  */
     "Duke of Destruction",
     "Nuclear Nightmare",
     "Death Machine",
     "Decimator",
     "Warmonger",
     "Mutilator",
     "Biohazard",
     "Destroyer",
     "Flamethrower",
     "Kiddie Krisper",
     "Terrorist",
     "Saboteur",
     "Violator",
     "Bloodletter",
     "Pyromaniac",
     "Menace",
     "Nuisance",
     "Peacekeeper",
     "Diplomat"
};
static struct player *vir=NULL;              /* virtual player on turn;    */
                                             /*   NULL also ends the ranks */
static int special=0;                        /* number of the Special card */

static void TellTarget(char *name);

/* How many cards has the player that can hurt somebody?  (not used)       */
static int
CountOffense(void)
{
     char *hand=vir->cards;
     int n=0;
     unsigned i;

     for (i=0 ; i < MAXCARD ; i++) {
          if (cards[i].type == MISSILE || cards[i].type == BOMBER
           || cards[i].type == PROPAGAND) {
               n+=hand[i];
          }
     }
     return(n);
}

/* How many cards has the player that protect him?  (not used)             */
static int
CountDefense(void)
{
     char *hand=vir->cards;
     int n=0;
     unsigned i;

     for (i=0 ; i < MAXCARD ; i++) {
          if (cards[i].type == JET || cards[i].type == ABM
           || cards[i].type == MIGRATION) {
               n+=hand[i];
          }
     }
     return(n);
}

/* How many cards of a type has the player?                                */
static int
CountType(int type)
{
     char *hand=vir->cards;
     int n=0;
     unsigned i;

     for (i=0 ; i < MAXCARD ; i++) {
          if (cards[i].type == type) {
               n+=hand[i];
          }
     }
     return(n);
}

/* The number of the card with this type and level, or 0.                  */
int
FindCardType(int type,unsigned level)
{
     int found=0;
     unsigned i;

     for (i=0 ; i < MAXCARD ; i++) {
          if (cards[i].type == type && cards[i].level == level) {
               found=1;
               break;
          }
     }
     return(found ? i : 0);
}

/* Picks somebody at the table: the one the Sysop chose, or anybody.       */
static unsigned
PickTarget(void)
{
     unsigned n=0;
     unsigned who=NOBODY;
     unsigned i;
     struct player *p;

     if (tables[vir->table].target != NOBODY
      && tables[vir->table].target != usrnum
      && AtTable(tables[vir->table].target,vir->table)
      && Player(tables[vir->table].target)->playing) {
          return(tables[vir->table].target);
     }
     for (i=0 ; i < nplayers ; i++) {
          if (usrnum != i && AtTable(i,vir->table)) {
               p=Player(i);
               if (p->playing) {
                    n++;
               }
          }
     }
     n=rand()%n+1;
     for (i=0 ; i < nplayers ; i++) {
          if (usrnum != i && AtTable(i,vir->table)) {
               p=Player(i);
               if (p->playing) {
                    n--;
                    if (n == 0) {
                         who=i;
                         break;
                    }
               }
          }
     }
     return(who);
}

/* Fires a MIRV missile with as many warheads as there are, up to ten.     */
static void
FireMirv(void)
{
     unsigned who;
     int card;
     unsigned n;

     who=PickTarget();
     card=FindCardType(WARHEAD,1);
     n=vir->cards[card];
     if (n > 10) {
          n=10;
     }
     vir->base=vir->card;
     vir->card=card;
     Launch(who,n);
     vir->card=0;
     vir->cards[card]-=n;
     if (Chance(70)) {
          TellTarget(Player(who)->name);
     }
}

/* Puts the biggest warhead that fits on the missile and fires it; 1 if
   there is one.                                                           */
static int
FireMissile(void)
{
     int fired=0;
     int card;
     unsigned level;
     unsigned who;

     card=FindCardType(WARHEAD,6);
     level=cards[vir->card].level;
     while (cards[card].type == WARHEAD) {
          if (cards[card].level <= level && vir->cards[card] > 0) {
               fired=1;
               vir->base=vir->card;
               vir->card=card;
               vir->cards[card]--;
               who=PickTarget();
               Launch(who,0);
               vir->card=0;
               if (Chance(20)) {
                    TellTarget(Player(who)->name);
               }
               break;
          }
          card++;
     }
     NOTRACE(fired);
     return(fired);
}

/* Drops a warhead from the bomber; 1 if there is one that fits.           */
static int
FireBomber(void)
{
     int fired=0;
     int card;
     unsigned who;

     card=FindCardType(WARHEAD,5);
     while (cards[card].type == WARHEAD) {
          if (cards[card].level <= 5 && vir->cards[card] > 0) {
               fired=1;
               vir->cards[card]--;
               who=PickTarget();
               if (Chance(20)) {
                    TellTarget(Player(who)->name);
               }
               BombRun(usrnum,who,card);
               break;
          }
          card++;
     }
     NOTRACE(fired);
     return(fired);
}

/* Starts a bomber or the biggest missile there is.                        */
static void
StartWeapon(void)
{
     unsigned card;
     int bomber;
     int small;
     int done;

     card=FindCardType(MISSILE,6);
     done=0;
     if (Chance(35)) {
          bomber=FindCardType(BOMBER,0);
          if (vir->cards[bomber] > 0) {
               vir->card=bomber;
               vir->base=0;
               vir->bombturns=5;
               vir->cards[bomber]--;
               TellPlayed(&cards[bomber]);
               SendTable(vir->table,NOBODY);
               return;
          }
     }
     small=FindCardType(WARHEAD,1);
     if (vir->cards[small] > 3) {
          int mirv=FindCardType(MIRV,0);

          if (vir->cards[mirv] > 0) {
               if (Chance(99)) {
                    vir->card=mirv;
                    vir->base=0;
                    vir->cards[mirv]--;
                    TellPlayed(&cards[mirv]);
                    return;
               }
          }
     }
     while (cards[card].type == MISSILE) {
          if (vir->cards[card] > 0) {
               vir->card=card;
               vir->base=0;
               vir->cards[card]--;
               done=1;
               TellPlayed(&cards[card]);
               break;
          }
          card++;
     }
     NOTRACE(done);
}

/* Puts up a defense.                                                      */
static void
PlayDefense(void)
{
     int card;
     int jet;
     int spy;
     int done;

     card=FindCardType(ABM,6);
     done=0;
     msgs.prf(OTHDEFN,countries[Player(usrnum)->country]);
     SendOthers();
     if (Chance(35)) {
          jet=FindCardType(JET,0);
          if (vir->cards[jet] > 0) {
               vir->cards[jet]--;
               AddDefense(jet);
               return;
          }
     }
     if (Chance(35)) {
          spy=FindCardType(COUNTERSP,0);
          if (vir->cards[spy] > 0) {
               vir->cards[spy]--;
               AddDefense(spy);
               return;
          }
     }
     while (cards[card].type == ABM) {
          if (vir->cards[card] > 0) {
               AddDefense(card);
               vir->cards[card]--;
               done=1;
               break;
          }
          card++;
     }
     NOTRACE(done);
}

/* Sends a spy.                                                            */
static void
PlaySpy(void)
{
     int card;
     unsigned who;
     unsigned mode;

     card=FindCardType(SPY,0);
     who=PickTarget();
     mode=2;
     if (Player(who)->card != 0 && Chance(50)) {
          mode++;
     }
     SpyOn(who,mode);
     vir->cards[card]--;
}

/* Plays an immigration card.                                              */
static void
PlayMigration(void)
{
     unsigned card;
     int done;

     card=FindCardType(MIGRATION,2);
     done=0;
     while (cards[card].type == MIGRATION) {
          if (vir->cards[card] > 0) {
               struct card *cp=&cards[card];

               msgs.prfrnd(cp->msgnum,countries[Player(usrnum)->country]);
               SendTable(Player(usrnum)->table,NOBODY);
               Player(usrnum)->popul+=Dice(cp->dice,6);
               vir->cards[card]--;
               done=1;
               break;
          }
          card++;
     }
     NOTRACE(done);
}

/* Fires an ABM of the missile's level, or a smaller one, at a missile.    */
static void
FireAbm(struct incoming *in)
{
     struct card *cp;
     char *defs;
     int card;
     int left;

     cp=&cards[in->base];
     card=FindCardType(ABM,cp->level);
     defs=vir->defs;
     left=3;
     while (cards[card].type == ABM) {
          if (defs[card] > 0) {
               defs[card]--;
               in->abm=card;
               break;
          }
          card--;
          left--;
          if (left == 0) {
               break;
          }
     }
}

/* Fires at all the missiles on their way.                                 */
static void
FireAbms(void)
{
     unsigned i;

     for (i=0 ; i < vir->nincoming ; i++) {
          FireAbm(&vir->incoming[i]);
     }
}

static void
PlaySpecial(void)
{
     SecretWeapon(PickTarget());
}

/* Plays a propaganda card; 1 if there is one.                             */
static int
PlayPropaganda(void)
{
     unsigned card;
     char *hand;
     int played;

     card=FindCardType(PROPAGAND,3);
     hand=vir->cards;
     played=0;
     while (cards[card].type == PROPAGAND) {
          if (hand[card] > 0) {
               played=1;
               Persuade(card,PickTarget());
               break;
          }
          card++;
     }
     return(played);
}

/* The turn of a virtual player.                                           */
static void
TakeTurn(void)
{
     int done=0;

     if (special == 0) {
          special=FindCardType(SPECIAL,0);
     }
     if (vir->nincoming) {
          FireAbms();
     }
     if (vir->card != 0) {
          if (cards[vir->card].type == MIRV) {
               done=1;
               FireMirv();
          }
          if (cards[vir->card].type == MISSILE && CountType(WARHEAD)) {
               done=FireMissile();
          }
          if (cards[vir->card].type == BOMBER && CountType(WARHEAD)) {
               done=FireBomber();
          }
     }
     if (!done && Chance(15) && CountType(SPY)) {
          done=1;
          PlaySpy();
     }
     if (!done && !tables[vir->table].war && Chance(40)) {
          done=PlayPropaganda();
     }
     if (!done && vir->cards[special] && Chance(20)) {
          PlaySpecial();
          done=1;
          vir->cards[special]--;
     }
     if (!done && CountType(MIGRATION) && Chance(30)) {
          PlayMigration();
          done=1;
     }
     if (!done) {
          if (CountType(MISSILE)) {
               if (CountType(ABM) && Chance(50)) {
                    PlayDefense();
               }
               else {
                    StartWeapon();
               }
          }
          else if (CountType(ABM)) {
               PlayDefense();
          }
          else {
               if (CountType(MIGRATION)) {
                    done=1;
                    PlayMigration();
               }
               if (!done && !tables[vir->table].war) {
                    done=PlayPropaganda();
               }
               if (!done && CountType(SPECIAL)) {
                    PlaySpecial();
               }
          }
     }
     Resolve(usrnum);
     if (!gone) {
          NextTurn(vir->table);
     }
     else {
          gone=0;
     }
     ShowPrompts();
}

/* Lets the virtual players that are on turn play.                         */
void
VirtualTick(void)
{
     unsigned i;

     for (i=VIRTUALS-1 ; i < VIRTUALS ; i--) {
          vir=&virtuals[i];
          usrnum=nterms+i;
          if (vir->playing && tables[vir->table].turn == usrnum) {
               TakeTurn();
          }
     }
     rtkick(virkick,VirtualTick);
}

/* A virtual player says something to the one he shoots at.                */
static void
TellTarget(char *name)
{
     strcpy(input,PickLine(VTALK1+(usrnum-nterms),name,ANYLINE));
     Talk();
     clrprf();
     msgs.prf(DEFCOLOR);
     SendTable(vir->table,NOBODY);
}

/* Reads the totals of a player; 0 if he has none yet.                     */
int
LoadScore(unsigned unum)
{
     int found=0;
     struct player *p;
     struct score rec;

     p=Player(unum);
     if (scores.get_eq(&rec,p->name,0)) {
          found=1;
          p->allkilled=rec.allkilled;
          p->nuked=rec.nuked;
          p->wins=rec.wins;
          p->overkills=rec.overkills;
     }
     else {
          p->allkilled=0L;
          p->nuked=0L;
          p->wins=0L;
          p->overkills=0L;
     }
     return(found);
}

/* Makes the record of a new player.                                       */
void
InsertScore(unsigned unum)
{
     static struct score empty={""};

     strcpy(empty.userid,Player(unum)->name);
     scores.insert(&empty);
}

/* Writes the totals of a player.                                          */
void
SaveScore(unsigned unum)
{
     struct player *p;
     struct score rec;

     p=Player(unum);
     if (scores.get_eq(&rec,p->name,0)) {
          rec.allkilled=p->allkilled;
          rec.nuked=p->nuked;
          rec.wins=p->wins;
          rec.overkills=p->overkills;
          scores.update(&rec);
     }
}

/* Writes the totals of the virtual players, one every ten minutes.        */
void
SaveVirtuals(void)
{
     static int next=0;

     SaveScore(nterms+next);
     next++;
     if (next == VIRTUALS) {
          next=0;
     }
     rtkick(600,SaveVirtuals);
}

/* HIGH                                                                    */
int
CmdHigh(char *,int)
{
     msgs.prf(HIINTR);
     HighScores();
     return(1);
}

/* Shows the five best players.                                            */
void
HighScores(void)
{
     int any=0;
     int n=0;
     struct score rec;

     msgs.prf(HIHDR);
     if (scores.query_hi(1)) {
          do {
               scores.get_current(&rec,1);
               if (rec.allkilled > 0L) {
                    any=1;
                    msgs.prf(HILINE,RankName(rec.allkilled),rec.userid,
                             NumText(rec.allkilled),rec.nuked,rec.overkills,
                             rec.wins);
                    n++;
                    if (n == 5) {
                         break;
                    }
               }
               else {
                    break;
               }
          } while (scores.step_prev());
     }
     if (!any) {
          msgs.prf(HIEMPTY);
     }
}

/* Turns a number of millions into text.                                   */
char *
NumText(unsigned long millions)
{
     static char text[80]="";
     unsigned long whole;
     unsigned long part;

     if (millions < 1000L) {
          sprintf(text,"%lu million",millions);
     }
     else if (millions < 1000000L) {
          whole=millions/1000L;
          part=millions%1000L;
          part/=10L;
          if (part%10L == 0L) {
               sprintf(text,"%lu.%lu billion",whole,part/10L);
          }
          else if (part > 0L) {
               sprintf(text,"%lu.%02lu billion",whole,part);
          }
          else {
               sprintf(text,"%lu billion",whole);
          }
     }
     else if (millions < 1000000000L) {
          whole=millions/1000000L;
          part=millions%1000000L;
          part/=10000L;
          if (part%10L == 0L) {
               sprintf(text,"%lu.%lu billion",whole,part/10L);
          }
          else if (part > 0L) {
               sprintf(text,"%lu.%02lu trillion",whole,part);
          }
          else {
               sprintf(text,"%lu trillion",whole);
          }
     }
     else {
          whole=millions/1000000000L;
          part=millions%1000000000L;
          part/=10000000L;
          if (part%10L == 0L) {
               sprintf(text,"%lu.%lu billion",whole,part/10L);
          }
          if (part > 0L) {
               sprintf(text,"%lu.%02lu quadrillion",whole,part);
          }
          else {
               sprintf(text,"%lu quadrillion",whole);
          }
     }
     return(text);
}

/* The rank of somebody who has killed that many millions.                 */
char *
RankName(unsigned long millions)
{
     int i;

     for (i=0 ; ranks[i] != NULL ; i++) {
          if (limits[i] <= millions) {
               break;
          }
     }
     return(ranks[i]);
}
