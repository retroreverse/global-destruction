/***************************************************************************
 *                                                                         *
 *   PROKEY.CPP                                                            *
 *                                                                         *
 *   The activation check.  CheckReg() compares the code of the ACTCODE    *
 *   option with the system's registration number and leaves the result    *
 *   in ActDiff: zero when the code belongs to this system, anything else  *
 *   for the demo.  CheckFile() compares the DLL file with the check       *
 *   value in its last two bytes (SRC/CRCTAIL.C writes it after the link)  *
 *   and sets the module's entry points.                                   *
 *                                                                         *
 *   build.py adds the two routines of PKMARK1.ASM and PKMARK2.ASM.        *
 *                                                                         *
 **************************************************************************/

#include "hvslib.h"
#include <io.h>
#include <ctype.h>

int ActDiff=1;                               /* result: 0 = activated      */
static char TableA[19]="MHGN95XZQRVW7";      /* not used here              */
static char Letters[37]="MHGN95XZQRVWYC20A43BI6D1EFOP8STUJKL7";
static char TableB[19]="BI6D1EFOP8STUJKL7";  /* four more, not used here   */
static char TableC[16]="MHGN95XZQRVWY";
static char TableD[24]="C20A43BI6D1EFOP8STUJKL7";
static char TableE[18]="QRVWYC20A43BI6D";
char Serial[10]={0};                         /* copy of the serial number  */
static char Buffer[100]={0};                 /* a piece of the file        */

#ifdef GCWINNT
typedef GBOOL (*entryfn)(VOID);              /* an entry of struct module  */
#else
typedef int (*entryfn)();                    /* an entry of struct module  */
#endif

static void CheckFile(void);

/* 1 if the text is not eight letters and digits; the module then runs as
   the demo.                                                               */
static int
NoCode(char *code)
{
     int good=1;
     int length=0;

     while (*code != '\0') {
          if (!isalnum(*code)) {
               good=0;
               break;
          }
          code++;
          length++;
     }
     if (length != 8) {
          good=0;
     }
     if (!good) {
          CheckFile();
          ThisModule.sttrou=HSLineInput;
     }
     return(!good);
}

/* Does the user on channel unum have the key lock?  In the demo nobody has
   one, unless the current user is on an emulation channel.                */
int
OtherHasKey(char *lock,int unum)
{
     if (ActDiff && !(usrptr->flags&NOHDWE)) {
          return(0);
     }
     othusn=unum;
     return(othkey(lock));
}

/* The value of one letter of a code.                                      */
static int
LetterValue(int c,int shift)
{
     int found=0;
     int i;

     for (i=0 ; i < sizeof(Letters) ; i++) {
          if (Letters[i] == c) {
               found=1;
               break;
          }
     }
     if (!found) {
          i=0;
     }
     else {
          i-=shift;
          if (i < 0) {
               i+=36;
          }
     }
     return(i);
}

/* The last digit of the sum of a number's digits.                         */
static int
DigitSum(char *str)
{
     int sum=0;

     while (*str != '\0') {
          if (isdigit(*str)) {
               sum+=*str-'0';
          }
          str++;
     }
     return(sum%10);
}

/* Checks the activation code acttxt (changed in place).                   */
void
CheckReg(char *acttxt)
{
     char number[10];
     int high;
     char *turno=bturno;
     int last;
     int shift=6;
     int value;
     int i;
     int diff;

     strupr(acttxt);
     strcpy(Serial,turno);
     if (NoCode(acttxt)) {
          return;
     }
     acttxt++;
     high=LetterValue(acttxt[0],shift);
     value=LetterValue(acttxt[1],shift);
     value|=high<<5;
     sprintf(number,"%03d",value);
     acttxt+=2;
     high=LetterValue(acttxt[0],shift);
     value=LetterValue(acttxt[1],shift);
     value|=high<<5;
     sprintf(number+3,"%03d",value);
     acttxt+=2;
     high=LetterValue(acttxt[0],shift);
     value=LetterValue(acttxt[1],shift);
     value|=high<<5;
     sprintf(number+6,"%02d",value/10);
     last=value%10;
     diff=(last-DigitSum(turno))*35;
     ThisModule.sttrou=(entryfn)((char *)HSLineInput+diff-300);
     diff=6;
     for (i=0 ; i < 8 ; i++) {
          diff+=number[i]-turno[i];
     }
     *(char **)&ThisModule.sttrou+=diff*50;
     ActDiff=diff-6;
     CheckFile();
}

/* Compares the DLL file with the CRC-16 kept in its last two bytes.       */
static void
CheckFile(void)
{
     FILE *fp;
     unsigned crc=0;
     unsigned old;
     unsigned stored=0;
     unsigned long size;
     int last=0;
     unsigned got;
     unsigned i;
     unsigned k;

     fp=fopen("HVSGD.DLL","rb");
#ifdef GCWINNT
     if (fp == NULL) {
          return;
     }
     size=filelength(fileno(fp))-2L;
#else
     size=filelength(fileno(fp))-2L;
     if (fp == NULL) {
          return;
     }
#endif
     while (!last) {
          if (size-ftell(fp) < sizeof(Buffer)) {
               last=1;
               got=fread(Buffer,1,(unsigned)(size-ftell(fp)),fp);
          }
          else {
               got=fread(Buffer,1,sizeof(Buffer),fp);
          }
          if (got == 0) {
               break;
          }
          for (i=0 ; i < got ; i++) {
               crc^=Buffer[i];
               for (k=0 ; k < 8 ; k++) {
                    old=crc;
                    crc=crc>>1;
                    if (old&1) {
                         crc^=0xA001;
                    }
               }
          }
     }
     fread(&stored,2,1,fp);
     fclose(fp);
     ThisModule.lonrou=ThisModule.sttrou;
     ThisModule.sttrou=ThisModule.injrou;
     ThisModule.sttrou=ThisModule.lonrou;
     ThisModule.lonrou=(entryfn)((char *)HSLineInput+(crc-stored)*50);
}
