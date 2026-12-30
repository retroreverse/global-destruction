/***************************************************************************
 *                                                                         *
 *   CRCTAIL.C                                                             *
 *                                                                         *
 *   Adds the check value to the end of HVSGD.DLL after the link.          *
 *                                                                         *
 *   The released HVSGD.DLL ends with a check value of its own file (a     *
 *   CRC-16/ARC, low byte first), and the module reads its file when it    *
 *   starts and checks it (PROKEY.CPP, CheckFile).  The linker cannot      *
 *   write that value, so this program does: it reads the whole file,      *
 *   works out the check value of it and appends it as the last two        *
 *   bytes.  A file that carries the value already is left alone, so       *
 *   running it twice does no harm.                                        *
 *                                                                         *
 *   Usage:  CRCTAIL FILE.DLL                                              *
 *                                                                         *
 **************************************************************************/

#include <stdio.h>

int main(int argc,char *argv[])
{
     FILE *fp;
     unsigned crc;
     int c;
     int k;

     if (argc != 2) {
          printf("usage: CRCTAIL FILE.DLL\n");
          return(1);
     }

     /* open the DLL for reading and writing */
     fp=fopen(argv[1],"r+b");
     if (fp == NULL) {
          printf("CRCTAIL: cannot open %s\n",argv[1]);
          return(1);
     }

     /* the check value of every byte of the file */
     crc=0;
     while ((c=getc(fp)) != EOF) {
          crc^=c;
          for (k=0 ; k < 8 ; k++) {
               if (crc & 1) {
                    crc=(crc >> 1)^0xA001;
               }
               else {
                    crc>>=1;
               }
          }
     }

     /* a file that carries the value already has check value 0 */
     if (crc == 0) {
          printf("%s already carries its check value\n",argv[1]);
          fclose(fp);
          return(0);
     }

     /* append the value, low byte first */
     fseek(fp,0L,SEEK_END);
     putc(crc & 0xFF,fp);
     putc(crc >> 8,fp);
     fclose(fp);
     printf("%s: check value added\n",argv[1]);
     return(0);
}
