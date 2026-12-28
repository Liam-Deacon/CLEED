/********************************************************************
  GH/12.10.00
   
     char *file2buffer (char *filename)

Changes:

  GH/25.09.92 - Creation
  GH/08.09.93 - include uncompress
  GH/12.10.00 - replace open, lseek, read by fopen, fseek, fread
********************************************************************/

#define ERROR

#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <strings.h>
#include <malloc.h>


static void check_name(const char *filename, int size)
/* the name must fit into the command line for uncompress, and the shell must not find a command in it */
{
 if( (int)strlen(filename) + 16 > size )
 {
#ifdef ERROR
  fprintf(stderr, " *** error: file name is too long: \"%s\"\n", filename);
#endif
  exit(1);
 }
 if( (strpbrk(filename, "\"$`") != NULL) || (strstr(filename, "\\\\") != NULL) )
 {
#ifdef ERROR
  fprintf(stderr, " *** error: could not open \"%s\". A compressed file cannot have \" $ ` or two "
          "backslashes in its name: rename the file or decompress it\n", filename);
#endif
  exit(1);
 }
}

char *file2buffer (char *filename)

/********************************************************************
 open file specified by filename and copy the content of the file
 to a nullterminated buffer.

 input: file name.
 return value: pointer to the buffer.
********************************************************************/

{
 char *buffer;
 char line_buffer[256];
 char uncomp;                     /* flag, if file was uncompressed */

 int len;
 long int nbytes;
 size_t   ntest;

 FILE *in_stream;

 uncomp =0;
 len = strlen(filename);
/* 
 - open file;
 - try uncompressing, if not successful otherwise
*/
 if( len < 2 || strcmp((filename+len-2),".Z") != 0 )
 {
  if ((in_stream = fopen(filename, "r") ) == NULL)
  {
#ifdef ERROR
   fprintf(stderr, " *** could not open \"%s\"\n", filename);
/*   exit(1); */
#endif
/* try uncompressing */
   fprintf(stderr, " *** trying to uncompress \"%s.Z\"\n", filename);
   check_name(filename, sizeof(line_buffer));
   sprintf(line_buffer,"uncompress \"%s.Z\"",filename);
   if (system(line_buffer))
   {
#ifdef ERROR
    fprintf(stderr, " *** error: uncompressing was also unsuccessful!\n");
    exit(1);
#endif
   } /* if system.. */
   else
   {
    if ((in_stream = fopen (filename, "r") ) == NULL)
    {
#ifdef ERROR
     fprintf(stderr, " *** error: could not open \"%s\"\n", filename);
     exit(1);
#endif
    }
   uncomp = 1;
/* uncompressed filename is stored in filename */
   } /* else */
  }  /* if first open failed */
 }   /* if != .Z */
 else
 {
/* uncompressed filename is stored in filename */
  check_name(filename, sizeof(line_buffer));
  strncpy(line_buffer,filename, len-2);
  line_buffer[len-2] = '\0';
  strcpy(filename,line_buffer);

/* uncompress */
  printf("\tuncompress \t\"%s.Z\" > \"%s\" \n",filename,filename);
  sprintf(line_buffer,"uncompress \"%s.Z\"",filename);
  if (system(line_buffer))
  {
#ifdef ERROR
   fprintf(stderr, " *** error: uncompressing was unsuccessful!\n");
   exit(1);
#endif
  } /* if system.. */
  else
  {
   if ((in_stream = fopen (filename, "r") ) == NULL)
   {
#ifdef ERROR
    fprintf(stderr, " *** error: could not open \"%s\"\n",line_buffer);
    exit(1);
#endif
   }
   uncomp = 1;
/* uncompressed filename is stored in filename */
  } /* else */
 }  /* else (.Z) */

/************************************************************ 
 - set file pointer to end of file and find size of file.
 - reset file pointer to beginning of file.
 - allocate memory for buffer.
************************************************************/

 fseek (in_stream, 0L, SEEK_END);
 nbytes = ftell(in_stream);
 fseek (in_stream, 0L, SEEK_SET);

#ifdef CONTROL
 fprintf(stdout, "(file2buffer): \"%s\" has %ld bytes \n", filename, nbytes);
#endif

 buffer = NULL;
 if ( (nbytes >= 0) && ((size_t)nbytes <= ((size_t)-1 - 2) / 13) )
  buffer = (char *)malloc((size_t)nbytes*13 + 2);
 if (buffer == NULL)
 {
#ifdef ERROR
  fprintf(stderr, ">file2buffer: *** error occurred allocating memory for \"%s\"\n",
          filename);
  fprintf(stderr, "                  (filesize: %ld)\n", nbytes+1);
#endif
  fclose(in_stream);
  exit(1);
 }

/************************************************************ 
 Read file to buffer
************************************************************/

 /* on Windows fewer than nbytes are read if lines end with CR LF */
 ntest = fread(buffer, 1, nbytes, in_stream);
 if ( !ferror(in_stream) && ((ntest > 0) || (nbytes == 0)) )
 {
  buffer[ntest] = '\0';
  buffer[ntest+1] = '\0';

#ifdef CONTROL  /* control output, if required */
  fprintf(stdout,"(file2buffer): %ld bytes read from \"%s\"\n",
	 (long)ntest, filename);
  /* fprintf(stdout,"(file2buffer): %s",buffer); */
#endif

  if (uncomp) 
  {
   printf("\tcompress \t\"%s\" > \"%s.Z\"\n",filename,filename);
   sprintf(line_buffer,"compress \"%s\"",filename);
   system(line_buffer);
  }
  fclose(in_stream);
  return(buffer);
 }
 else
 {
#ifdef ERROR
  fprintf(stderr, ">file2buffer: %ld of %ld bytes read from \"%s\"\n",
	 (long)ntest, nbytes, filename);
#endif
  free(buffer);
  if (uncomp) 
  {
   printf("\tcompress \t\"%s\" > \"%s.Z\"\n",filename,filename);
   sprintf(line_buffer,"compress \"%s\"",filename);
   system(line_buffer);
  }
  fclose(in_stream);
  return(NULL);
 }
}
