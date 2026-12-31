/***************************************************************************
 *                                                                         *
 *   BTFILE.CPP                                                            *
 *                                                                         *
 *   The Btrieve file class (btfile) of the module developer's library.  A *
 *   btfile wraps one Btrieve file of the kernel (BTVFILE): every operation*
 *   first makes the object's file the kernel's current one (setbtv) unless*
 *   it already is, then runs the kernel's operation on it.                *
 *                                                                         *
 **************************************************************************/

#include "hvslib.h"

/* make my file the kernel's current Btrieve file, unless it already is  */
/* (a macro, not an inline member: BC 3.1 does not expand an inline one  */
/* that contains an if)                                                  */
#ifdef GCWINNT
#define SELECT setbtv(bb);
#else
#define SELECT if (bb != ::bb) { setbtv(bb); }
#endif

/*
Makes an empty object: no Btrieve file is attached yet.
*/
btfile::btfile()                   /* empty object, no file yet            */
{
     reset();
}

/*
Opens the Btrieve file called name with records of reclen bytes and owns
it.  The two pointers are cleared first, as the original does, before open
fills them in.
*/
btfile::btfile(                    /* open a file by name                  */
char *name,                        /*   file name                          */
int reclen)                        /*   record length                      */
{
     data=NULL;
     bb=NULL;
     open(name,reclen);
}

/*
Makes an object that uses a file somebody else already opened. The
object does not own the file and never closes it.
*/
btfile::btfile(                    /* use a file somebody else opened      */
BTVFILE *b)                        /*   the open file                      */
{
     attach(b);
}

/*
Forgets the file without closing it: the file pointer and the record
buffer pointer are both cleared.
*/
void
btfile::reset()                    /* forget the file (no close)           */
{
     bb=NULL;
     data=NULL;
}

/*
Opens the Btrieve file called name, with records of reclen bytes,
through the kernel (opnbtv). The object owns the file and closes it
itself.
*/
void
btfile::open(                      /* open a file and own it               */
char *name,                        /*   file name                          */
int reclen)                        /*   record length                      */
{
     bb=opnbtv(name,reclen);
     data=bb->data;
     owns=1;
}

/*
Uses a file that is already open. The
object does not own the file.
*/
void
btfile::attach(                    /* use an open file, do not own it      */
BTVFILE *b)                        /*   the open file                      */
{
     bb=b;
     data=b->data;
     owns=0;
}

/*
Closes the file, but only when this object opened it itself.  A file that
was attached is left open for its real owner.
*/
void
btfile::close()                    /* close the file if owned              */
{
     if (bb != NULL && owns != 0) {
          clsbtv(bb);
          bb=NULL;
          data=NULL;
     }
}

/*
Closes the file when the object goes away, if the object owns it.
*/
btfile::~btfile()                  /* destructor: close if owned           */
{
     close();
}

/*
Makes this object's file the kernel's current Btrieve file.
*/
void
btfile::set()                      /* make this the current file           */
{
     setbtv(bb);
}

/* the operations below all start with SELECT, then call the kernel's    */
/* routine of the same name (the member names say what the call does)    */

/*
Updates the current record with the contents of rec (updbtv). The file
is made current first.
*/
void
btfile::update(                    /* update the current record (updbtv)   */
void *rec)                         /*   the new record contents            */
{
     SELECT
     updbtv(rec);
}

/*
Updates the current record with a record of the given length (upvbtv).
The file is made current first.
*/
void
btfile::updatev(                   /* update, variable length (upvbtv)     */
void *rec,                         /*   the new record contents            */
int length)                        /*   the record length                  */
{
     SELECT
     upvbtv(rec,length);
}

/*
Inserts the record rec as a new record (insbtv). The file is made
current first.
*/
void
btfile::insert(                    /* insert a record (insbtv)             */
void *rec)                         /*   the record                         */
{
     SELECT
     insbtv(rec);
}

/*
Inserts a record of the given length (invbtv). The file is made current
first.
*/
void
btfile::insertv(                   /* insert, variable length (invbtv)     */
void *rec,                         /*   the record                         */
int length)                        /*   the record length                  */
{
     SELECT
     invbtv(rec,length);
}

/*
Deletes the current record (delbtv). The file is made current first.
*/
void
btfile::remove()                   /* delete the current record (delbtv)   */
{
     SELECT
     delbtv();
}

/*
Sets the kernel's open mode for files opened afterwards (omdbtv). It is
the only operation that does not make the file current first, because
the open mode is a setting of the kernel and not of one file.
*/
void
btfile::openmode(                  /* set the open mode (omdbtv)           */
int mode)                          /*   the kernel's open-mode value       */
{
     omdbtv(mode);
}

/*
Returns the length of the last record read (llnbtv). The file is made
current first.
*/
int
btfile::length()                   /* length of the last record (llnbtv)   */
{
     SELECT
     return(llnbtv());
}

/*
Reads the record whose key equals key (obtbtv, option 5) by the key
number keynum. Returns the kernel's success flag.
*/
int
btfile::get_eq(                    /* get equal (obtbtv option 5)          */
void *rec,                         /*   record buffer                      */
void *key,                         /*   key value                          */
int keynum)                        /*   key number                         */
{
     SELECT
     return(obtbtv(rec,key,keynum,5));
}

/*
Reads the first record whose key is greater than or equal to key
(obtbtv, option 9) by the key number keynum. Returns the kernel's
success flag.
*/
int
btfile::get_ge(                    /* get greater or equal (option 9)      */
void *rec,                         /*   record buffer                      */
void *key,                         /*   key value                          */
int keynum)                        /*   key number                         */
{
     SELECT
     return(obtbtv(rec,key,keynum,9));
}

/*
Steps to the next record in key order (qnpbtv, option 56). Returns the
kernel's success flag.
*/
int
btfile::step_next()                /* step to the next record (qnpbtv 56)  */
{
     SELECT
     return(qnpbtv(56));
}

/*
Steps to the previous record in key order (qnpbtv, option 57). Returns
the kernel's success flag.
*/
int
btfile::step_prev()                /* step to the previous (qnpbtv 57)     */
{
     SELECT
     return(qnpbtv(57));
}

/*
Reads the current record again (gabbtv at the current absolute position)
into rec, by the key number keynum.
*/
void
btfile::get_current(               /* re-read the current record (gabbtv)  */
void *rec,                         /*   record buffer                      */
int keynum)                        /*   key number                         */
{
     SELECT
     gabbtv(rec,absbtv(),keynum);
}

/*
Returns the number of records in the file (cntrbtv).
*/
long
btfile::count()                    /* number of records (cntrbtv)          */
{
     SELECT
     return(cntrbtv());
}

/*
Returns the absolute position of the current record (absbtv).
*/
long
btfile::position()                 /* position of the current (absbtv)     */
{
     SELECT
     return(absbtv());
}

/*
Reads the record at the absolute position pos into rec (gabbtv), by the
key number keynum.
*/
void
btfile::get_abs(                   /* get by absolute position (gabbtv)    */
void *rec,                         /*   record buffer                      */
long pos,                          /*   absolute position                  */
int keynum)                        /*   key number                         */
{
     SELECT
     gabbtv(rec,pos,keynum);
}

/*
Acquires the record at the absolute position pos into rec (aabbtv), by
the key number keynum. Returns the kernel's success flag.
*/
int
btfile::acq_abs(                   /* acquire by position (aabbtv)         */
void *rec,                         /*   record buffer                      */
long pos,                          /*   absolute position                  */
int keynum)                        /*   key number                         */
{
     SELECT
     return(aabbtv(rec,pos,keynum));
}

/*
Asks whether the file has any record, positioning on the lowest key of
keynum (qrybtv, option 62). Returns the kernel's success flag.
*/
int
btfile::query_lo(                  /* query the lowest key (qrybtv 62)     */
int keynum)                        /*   key number                         */
{
     SELECT
     return(qrybtv(NULL,keynum,62));
}

/*
Asks whether the file has any record, positioning on the highest key of
keynum (qrybtv, option 63). Returns the kernel's success flag.
*/
int
btfile::query_hi(                  /* query the highest key (qrybtv 63)    */
int keynum)                        /*   key number                         */
{
     SELECT
     return(qrybtv(NULL,keynum,63));
}

/*
Asks whether a record with the key value key exists (qrybtv, option 55).
Returns the kernel's success flag.
*/
int
btfile::query_eq(                  /* query equal (qrybtv 55)              */
void *key,                         /*   key value                          */
int keynum)                        /*   key number                         */
{
     SELECT
     return(qrybtv(key,keynum,55));
}

/*
Asks for the first record whose key is greater than or equal to key
(qrybtv, option 59). Returns the kernel's success flag.
*/
int
btfile::query_ge(                  /* query greater or equal (qrybtv 59)   */
void *key,                         /*   key value                          */
int keynum)                        /*   key number                         */
{
     SELECT
     return(qrybtv(key,keynum,59));
}
