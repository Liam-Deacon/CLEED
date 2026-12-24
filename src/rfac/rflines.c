int rf_lines( char *buffer)
/*
 count '\r' and '\n' in buffer.
 
 return value: number of lines.
*/
{
 int lines;
 long i;

 lines = 0;
 for(i = 0L; buffer[i] != '\0'; i++)
  if ( (buffer[i] == '\n') || (buffer[i] == '\r') )
  {
   lines ++;
  }
 return(lines);
}
/**********************************************************************/
int rf_blank( const char *line)
/*
 return value: 1 if there are only blanks up to the end of the line, else 0.
*/
{
 while ( (*line == ' ') || (*line == '\t') ) line ++;
 return( (*line == '\n') || (*line == '\r') || (*line == '\0') );
}
/**********************************************************************/
int rf_nclines( char *buffer)
/*
 count lines which are neither blank nor comments (starting with '#').
 The last line does not need a line terminator.

 return value: number of lines.
*/
{
 int lines;
 long i;

 lines = 0;
 i = 0L;
 while (buffer[i] != '\0')
 {
  if ( (buffer[i] != '#') && !rf_blank(buffer + i) ) lines ++;

  while ( (buffer[i] != '\n') && (buffer[i] != '\r') && (buffer[i] != '\0') )
   i ++;
  if (buffer[i] != '\0') i ++;
 }
 return(lines);
}
/**********************************************************************/
int rf_clines( char *buffer)
/*
 count '\r' and '\n' in buffer.
	       if 1 count comment lines,
 return value: number of lines.
*/
{
 int comm;
 long i;

 if (buffer[0] == '#') comm = 1;
 else                  comm = 0;

 for(i = 0L; buffer[i] != '\0'; i++)
 {
  if ( (buffer[i] == '\n') || (buffer[i] == '\r') )
  {
   if ( buffer[i+1] == '#' ) comm ++;
  }
 }
 return(comm);
}
/**********************************************************************/
