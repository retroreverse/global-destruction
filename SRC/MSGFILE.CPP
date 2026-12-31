/***************************************************************************
 *                                                                         *
 *   MSGFILE.CPP                                                           *
 *                                                                         *
 *   The message-file class (msgfile) of the module developer's library.  A*
 *   msgfile wraps one message file (.MCV): it opens and closes the file,  *
 *   makes it the kernel's current message block before each use, and reads*
 *   the options and texts of it.                                          *
 *                                                                         *
 **************************************************************************/

#include "hvslib.h"
#ifdef GCWINNT
#include <stdarg.h>
#endif

/* the text pmlt() is given                                                */
char mltbuf[2048];

/*
Makes a message-file object.  Called with no object (this is NULL, the
object comes from "new") the compiler allocates the 6 bytes first.  The
new object has no file open and switches to it before each use (reset(1)).
*/
msgfile::msgfile()
{
     reset(1);
}

/*
Lets the kernel set up room for a message file of maxsiz bytes (inimsg).
*/
void
msgfile::init(unsigned maxsiz)
{
     inimsg(maxsiz);
}

/*
Opens the message file mcvfil (opnmsg). A file that is open already is
closed first.
*/
void
msgfile::open(char *mcvfil)
{
     if (mb != NULL) {
          close();
     }
     mb=opnmsg(mcvfil);
     usembk=1;
}

/*
Forgets the file (none is open) and sets whether setmbk is used before
each use.
*/
void
msgfile::reset(int usembk)
{
     this->usembk=usembk;
     mb=NULL;
}

/*
Sets whether setmbk is used before each use, forgets any file and opens
the message file mcvfil.
*/
void
msgfile::reset(char *mcvfil,int usembk)
{
     this->usembk=usembk;
     mb=NULL;
     open(mcvfil);
}

/*
Closes the message file, if one is open.
*/
void
msgfile::close()
{
     if (mb != NULL) {
          clsmsg(mb);
          mb=NULL;
     }
}

/*
Closes the message file when the object goes away.
*/
msgfile::~msgfile()
{
     close();
}

/*
Formats message msgnum of this file with the extra arguments and appends it
to the output buffer (prfptr moves on past what was written).
*/
void
msgfile::prf(int msgnum,...)
{
     int n;
     char *msg;
     va_list ap;

     if (usembk) {
          setmbk();
     }
     msg=::getmsg(msgnum);
#ifdef GCWINNT
     va_start(ap,msgnum);
     n=vsprintf(prfptr,msg,ap);
     va_end(ap);
#else
     ap=(va_list)(&msgnum+1);
     n=vsprintf(prfptr,msg,ap);
#endif
     prfptr+=n;
}

/*
Formats message msgnum with the extra arguments into the work area mltbuf
and gives it to the kernel's pmlt (multi-line text).
*/
void
msgfile::pmlt(int msgnum,...)
{
     char *msg;
     va_list ap;

     if (usembk) {
          setmbk();
     }
     msg=::getmsg(msgnum);
#ifdef GCWINNT
     va_start(ap,msgnum);
     vsprintf(mltbuf,msg,ap);
     va_end(ap);
#else
     ap=(va_list)(&msgnum+1);
     vsprintf(mltbuf,msg,ap);
#endif
     ::pmlt("%s",mltbuf);
}

/*
Prints one of several alternative texts: the message msgnum holds the
count of alternatives, a random one of msgnum+1 .. msgnum+count is
formatted into the output buffer.  A count of zero is a fatal error.
*/
void
msgfile::prfrnd(int msgnum,...)
{
     int n;
     char *raw;
     char *msg;
     va_list ap;
     int count;

     if (usembk) {
          setmbk();
     }
     /* the message itself holds the number of alternatives */
     raw=::rawmsg(msgnum);
     count=(int)atol(raw);
     if (count == 0) {
          catastro("ZERO COUNT IN RANDOM MSG NO. %d",msgnum);
     }
     /* pick one of them at random */
     msgnum+=rand()%count+1;
     msg=::getmsg(msgnum);
#ifdef GCWINNT
     va_start(ap,msgnum);
     n=vsprintf(prfptr,msg,ap);
     va_end(ap);
#else
     ap=(va_list)(&msgnum+1);
     /* format it into the output buffer */
     n=vsprintf(prfptr,msg,ap);
#endif
     prfptr+=n;
}

/*
Formats a text of the caller (no message file) into the output buffer.
*/
void
msgfile::prfstr(char *format,...)
{
     int n;
     va_list ap;

#ifdef GCWINNT
     va_start(ap,format);
     n=vsprintf(prfptr,format,ap);
     va_end(ap);
#else
     ap=(va_list)(&format+1);
     n=vsprintf(prfptr,format,ap);
#endif
     prfptr+=n;
}

/*
Formats a text of the caller (no message file) with the extra arguments
into the work area mltbuf and gives it to the kernel's pmlt.
*/
void
msgfile::pmltstr(char *format,...)
{
     va_list ap;

#ifdef GCWINNT
     va_start(ap,format);
     vsprintf(mltbuf,format,ap);
     va_end(ap);
#else
     ap=(va_list)(&format+1);
     vsprintf(mltbuf,format,ap);
#endif
     ::pmlt("%s",mltbuf);
}

/*
Appends one character to the output buffer and ends the buffer with a
zero byte.
*/
void
msgfile::prfchr(char c)
{
     *prfptr++=c;
     *prfptr=0;
}

/*
Returns the number option msgnum of this file, kept between floor and
ceiling.
*/
int
msgfile::numopt(int msgnum,int floor,int ceiling)
{
     if (usembk) {
          setmbk();
     }
     return(::numopt(msgnum,floor,ceiling));
}

/*
Returns the long number option msgnum of this file, kept between floor
and ceiling.
*/
long
msgfile::lngopt(int msgnum,long floor,long ceiling)
{
     if (usembk) {
          setmbk();
     }
     return(::lngopt(msgnum,floor,ceiling));
}

/*
Returns the hexadecimal option msgnum of this file, kept between floor
and ceiling.
*/
unsigned
msgfile::hexopt(int msgnum,unsigned floor,unsigned ceiling)
{
     if (usembk) {
          setmbk();
     }
     return(::hexopt(msgnum,floor,ceiling));
}

/*
Returns the yes/no option msgnum of this file.
*/
int
msgfile::ynopt(int msgnum)
{
     if (usembk) {
          setmbk();
     }
     return(::ynopt(msgnum));
}

/*
Returns the character option msgnum of this file.
*/
int
msgfile::chropt(int msgnum)
{
     if (usembk) {
          setmbk();
     }
     return(::chropt(msgnum));
}

/*
Returns the string option msgnum of this file.
*/
char *
msgfile::stgopt(int msgnum)
{
     if (usembk) {
          setmbk();
     }
     return(::stgopt(msgnum));
}

/*
Tells whether the user has the key named by option msgnum of this file.
*/
int
msgfile::hasmkey(int msgnum)
{
     if (usembk) {
          setmbk();
     }
     return(::hasmkey(msgnum));
}

/*
Tells whether the user has the key lock. It does not use the message
file.
*/
int
msgfile::haskey(char *lock)
{
     return(::haskey(lock));
}

/*
Returns the text of message msgnum, formatted by the kernel.
*/
char *
msgfile::getmsg(int msgnum)
{
     if (usembk) {
          setmbk();
     }
     return(::getmsg(msgnum));
}

/*
Returns the text of message msgnum as it stands in the file.
*/
char *
msgfile::rawmsg(int msgnum)
{
     if (usembk) {
          setmbk();
     }
     return(::rawmsg(msgnum));
}

/*
Makes this file the kernel's current message block, if it is open.
*/
void
msgfile::setmbk()
{
     if (mb != NULL) {
          ::setmbk(mb);
     }
}
