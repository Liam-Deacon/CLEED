/********************************************************************
  GH/25.09.92
********************************************************************/

int bgets(char *buffer, long offset, long max, char *string)

/*
 copy a single line (terminated by '\n', '\r' or '\r\n') from a
 nullterminated buffer into string. Characters that do not fit into
 string are skipped.

 input: buffer, string
	offset starting point in buffer.
	max    size of string (including '\0').
 return value: offset of the next line relative to offset,
               -1 at the end of buffer.
*/

{
 long i, j;
 
 string[0] = '\0';
 if (buffer[offset] == '\0') return(-1);

 for (i = offset, j = 0;
      (buffer[i] != '\n') && (buffer[i] != '\r') && (buffer[i] != '\0');
      i ++)
 {
  if (j < max - 1) string[j ++] = buffer[i];
 }
 string[j] = '\0';

 /* stay at the end of buffer if there is no line terminator */
 if ((buffer[i] == '\r') && (buffer[i+1] == '\n')) i ++;
 return( (int)(i - offset) + ((buffer[i] == '\0') ? 0 : 1) );
}
