/* Worldgroup 3.x NT Btrieve -> DFA compatibility wrappers for Global Destruction (HVSGD.DLL). */
#include "gcomm.h"
#include "majorbbs.h"

#ifdef __cplusplus
extern "C" {
#endif

static char gcr_scratch[4096];

/* Open a Btrieve database through the Worldgroup 3.x NT DFA layer. */
DFAFILE *opnbtv(char *fn, int sz) { return dfaOpen(fn, (USHORT)sz, NULL); }
/* Close a DFA-backed Btrieve database. */
void clsbtv(DFAFILE *fp) { dfaClose(fp); }
/* Select the active DFA block for subsequent operations. */
void setbtv(DFAFILE *fp) { dfaSetBlk(fp); }
/* Restore the previously selected DFA block. */
void rstbtv(void) { dfaRstBlk(); }
/* Update the current fixed-length record. */
void updbtv(void *buf) { dfaUpdate(buf); }
/* Update the current variable-length record. */
void upvbtv(void *buf, int len) { dfaUpdateV(buf, (USHORT)len); }
/* Insert a new fixed-length record. */
void insbtv(void *buf) { dfaInsert(buf); }
/* Insert a new variable-length record. */
void invbtv(void *buf, int len) { dfaInsertV(buf, (USHORT)len); }
/* Delete the current record. */
void delbtv(void) { dfaDelete(); }
/* Set the DFA open mode for subsequent opens. */
void omdbtv(int mode) { dfaMode((SHORT)mode); }
/* Return the length of the last record read. */
int llnbtv(void) { return (int)dfaLastLen(); }
/* Acquire a record by key (using a scratch buffer when rec is NULL). */
int obtbtv(void *rec, void *key, int keynum, int opt) {
     return (int)dfaAcqLock(rec != NULL ? rec : (void *)gcr_scratch,
                            key, (SHORT)keynum, (USHORT)opt, 0);
}
/* Step the DFA cursor to the next or previous indexed record. */
int qnpbtv(int opt) { return (int)dfaQueryNP((USHORT)opt); }
/* Fetch the record at an absolute position (using scratch when rec is NULL). */
void gabbtv(void *rec, long pos, int keynum) {
     dfaGetAbs(rec != NULL ? rec : (void *)gcr_scratch, (ULONG)pos, (SHORT)keynum);
}
/* Try to acquire the record at an absolute position. */
int aabbtv(void *rec, long pos, int keynum) {
     return (int)dfaAcqAbs(rec != NULL ? rec : (void *)gcr_scratch,
                           (ULONG)pos, (SHORT)keynum);
}
/* Return the absolute position of the current record. */
long absbtv(void) { return (long)dfaAbs(); }
/* Return the number of records in the current DFA file. */
long cntrbtv(void) { return (long)dfaCountRec(); }
/* Query the DFA index without copying record data. */
int qrybtv(void *key, int keynum, int opt) {
     return (int)dfaQuery(key, (SHORT)keynum, (USHORT)opt);
}

#ifdef __cplusplus
}
#endif
