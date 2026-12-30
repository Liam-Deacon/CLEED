/********************************************************************
GH/11.08.95

  file contains function:

  struct crelist *cr_rdcleed( struct crivcur *iv_cur,
                               char *buffer,
                               char *index_list, int keep_lost )

 Read theoretical IV curves from CLEED program

 Changes:

 GH/11.08.95 - Creation (copy from rfrdvhbeams.c)
 GH/12.10.00 - bug fixed in comparing neng with number of lines.

********************************************************************/
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>

#include "crfac.h"       /* rf specific definitions */
#include "read_number.h"

/*
#define CONTROL
*/

#define WARNING
#define ERROR



struct crelist *cr_rdcleed( struct crivcur *iv_cur,
			    char *buffer, 
			    char *index_list, int keep_lost )

/*********************************************************************
Read theoretical IV curves (one per geometry) for the beams 
listed in index_list from buffer.

The input file must be compatible with the output from CLEED:

  <comment line(s)    ("# "  followed by arbitrary comment) >
  <number of energies ("#en" followed by an integer number) >
  <number of beams    ("#bn" followed by an integer number) >
  <beam indices       ("#bi" followed by an integer and two real numbers) >
  <energy> <intensity> <intensity> ..... (all in one line)

NOTE:
The number of beams must appear before the  the first beam index is read.
There is one list of beams in the file, and each beam is there once. The programs
write such files. A file with a second list, for example two results which were joined
by hand, is an error: its columns can belong to other beams.

Simultaneously it will be checked if the input list is ordered and
equidistant according to energy.

parameters: - iv_cur: pointer to structure crivcur. All available
            information about the theoretical IV curve will be
            stored in this structure. sort and equidist falgs will be
	    set.
            - buffer: file buffer containing theoretical input.
            - index_list: command line for interpreter rfintindl.
	    Syntax: see cr_intindl
            - keep_lost: a beam which does not exist gives a curve without
              points (the_leng = 0).

return value: pointer to the IV curve (struct crelist). The
	      list is terminated by a pair of negative values.
              NULL, if there are less than two non-zero intensities, and
              keep_lost is 0.
*********************************************************************/

{

  int iaux;
  int i;
  int i_read;                       /* counter */
  const char *text;
  int i_eng, i_beam;                /* counters */
  int lines, len;
  int n_beam, n_eng;
  int line = 1;                     /* number of the line in line_buffer */
  int first_line = 1;               /* flag: no energy was read yet */

  long offs, data_offs;
  long buffer_len;

  real max_int,                    /* list of max. intensity */ 
       int_sum;                    /* sum of all intensities */

  char *line_buffer;

  struct crelist *list;
  struct rfspot *beam;

/********************************************************************
 Read non-data input:
  - skip comment.
  - find number of energies in this file;
  - find number of beams in this file;
  - read indices.
********************************************************************/

  /* Allocate STRSZ bytes for line_buffer to read non-data input */
  line_buffer = (char *)malloc( STRSZ * sizeof(char) + 1 );
  if (line_buffer == NULL)
  {
    #ifdef ERROR
    fprintf(STDERR, "*** error (cr_rdcleed): allocation error (line_buffer)\n");
    #endif
    exit(1);
  }

  /* Reset n_beam, e_eng */
  n_beam = 0;
  n_eng = 0;
  beam = NULL;
  list = NULL;

  i_read = 0;

  offs = data_offs = 0L;

  /* Read first comment line */
  offs += (long)bgets(buffer, offs, (long) STRSZ, line_buffer);

/************************************************
 Check the current line for usable information
************************************************/
  for( ; *line_buffer == '#'; line ++)
  {
 
    /* Read number of beams and allocate memory for list beam */
    if(strncmp(line_buffer+1, "bn", 2) == 0)
    {
      if( (sscanf(line_buffer+3, "%d", &n_beam) != 1) || (n_beam < 1) )
      {
        #ifdef ERROR
        fprintf(STDERR, "*** error (cr_rdcleed): invalid number of beams\n");
        #endif
        exit(1);
      }
      text = strstr(buffer + offs, "#bn");           /* offs is the start of the next line */
      /* only a line which begins with "#bn" and a number is a list, "#bnote" is a comment */
      while( (text != NULL) && ( ((text[-1] != '\n') && (text[-1] != '\r')) || (sscanf(text + 3, "%d", &i) != 1) ) )
        text = strstr(text + 1, "#bn");
      if( text != NULL )
      {
        #ifdef ERROR
        for(line ++; text > buffer + offs; text --) line += (text[-1] == '\n');
        fprintf(STDERR, "*** error (cr_rdcleed): line %d of the theoretical input begins a second list of beams (#bn). "
                "Only one list can be used, and the columns behind the second one can be other beams\n", line);
        #endif
        exit(1);
      }
      beam = (struct rfspot *) malloc( (n_beam+1)*sizeof(struct rfspot)*13);
     
      if( beam == NULL )
      {
        #ifdef ERROR
        fprintf(STDERR, "*** error (cr_rdcleed): allocation error (beam)\n");
        #endif
        exit(1);
      }
      for (i = 0; i < n_beam; i++) beam[i].index1 = 1.e30;          /* not read yet */

    } /* bn */

    /* Read beam indices */
    if(strncmp(line_buffer+1, "bi", 2) == 0)
    {
      if( beam == NULL)
      {
        #ifdef ERROR
        fprintf(STDERR, "*** error (cr_rdcleed): "
            "attempt to read beam indices into unallocated list\n");
        #endif
        exit(1);
      }

      i_beam = -1;
      sscanf(line_buffer+3, "%d", &i_beam);
      if((i_beam >= 0) && (i_beam < n_beam))
      {
        const char *reason = (beam[i_beam].index1 > 1.e29) ? NULL : "is there twice";

        #ifdef REAL_IS_DOUBLE
        iaux = sscanf(line_buffer+3, "%*d %lf %lf",
        #endif
        #ifdef REAL_IS_FLOAT
        iaux = sscanf(line_buffer+3, "%*d %f %f",
        #endif
              &beam[i_beam].index1,         /* beam indices */
              &beam[i_beam].index2 );
        if (iaux != 2) reason = "has no indices";
        for (i = 0; (reason == NULL) && (i < n_beam); i++)
        {
          if ((i != i_beam) && (beam[i].index1 == beam[i_beam].index1) && (beam[i].index2 == beam[i_beam].index2))
            reason = "has the indices of another beam";
        }
        if (reason != NULL)                 /* the curve of this beam would not be clear */
        {
          #ifdef ERROR
          fprintf(STDERR, "*** error (cr_rdcleed): beam %d %s, see line %d of the theoretical input\n",
                  i_beam, reason, line);
          #endif
          exit(1);
        }
        i_read ++;

        #ifdef CONTROL
        fprintf(STDCTR, "(cr_rdcleed):\t%d:\t(%5.2f,%5.2f)\n",
	       i_beam, beam[i_beam].index1, beam[i_beam].index2 );
        #endif
      }
      else
      {
        #ifdef ERROR
        fprintf(STDERR,
               "*** error (cr_rdcleed): beam index exceeds limit (%d/%d)\n", 
               i_beam, n_beam);
        #endif
        exit(1);
      }
      
    } /* bi */

    /* Read number of energies */
    if(strncmp(line_buffer+1, "en", 2) == 0)
    {
      sscanf(line_buffer+3, "%d", &n_eng);
    } /* en */

/************************************************
 Read next line
************************************************/

    data_offs = offs;
    offs += (long)bgets(buffer, offs, (long) STRSZ, line_buffer);

  } /* while *line_buffer == "#" */

/********************************************************************
 At this point all necessary information should be known
 - Check some of the numbers
 - Call cr_intindl
 - Allocate memory for list
********************************************************************/

  if((i_read != n_beam) || (beam == NULL))
  {
    #ifdef ERROR
    fprintf(STDERR,
      "*** error (cr_rdcleed): numbers of beams do not match "
      "(read: %d/n_beam: %d)\n", i_read, n_beam);
    #endif
    exit(1);
  }

  /* Changed 12.10.00: if( (lines = rf_nclines(buffer+offs) ) != n_eng) */
  if( (lines = rf_nclines(buffer+data_offs) ) != n_eng)
  {
    #ifdef ERROR
    fprintf(STDERR, "*** error (cr_rdcleed): "
            "numbers of energies do not match (lines: %d/n_eng: %d)\n",
            lines, n_eng);
    #endif
    exit(1);
  }

  i_read = cr_intindl(index_list, beam, n_beam);
  if (i_read < 0)
  {
    #ifdef ERROR
    fprintf(STDERR, "*** error (cr_rdcleed): \"ti=%s\" is not a list of beams like "
            "(1,0)*0.5+(0,1)*0.5\n", index_list);
    #endif
    exit(1);
  }
  if (i_read < 1)
  {
    #ifdef ERROR
    fprintf(STDERR, "%s (cr_rdcleed): "
            "no beam of \"%s\" is in the theoretical input\n", keep_lost ? "* warning" : "*** error", index_list);
    #endif
    if (!keep_lost) exit(1);
  }

/* 
 Allocate list 
 number of IV curves = number of data sets per energy (n_geo = 1)
 length of one IV curve = n_eng
*/
  list = (struct crelist *) malloc( (n_eng+1)*sizeof(struct crelist)*13);
  
  if( list == NULL)
  {
    #ifdef ERROR   /* error output */
    fprintf(STDERR,"*** error (cr_rdcleed): allocation error (list) \n");
    #endif
    exit(1);
  }

/********************************************************************
 write energy intensity pairs to list
********************************************************************/
/* 
  Allocate enough memory for the longest line
*/
  free(line_buffer);
  for (offs = data_offs, buffer_len = 0; buffer[offs] != '\0'; offs += (long)len)
  {
    len = (int)strcspn(buffer + offs, "\r\n");
    if (len >= buffer_len) buffer_len = (long)len + 1;
    if (buffer[offs + len] != '\0') len ++;
  }
  line_buffer = (char *)malloc(buffer_len * sizeof(char));
  if (line_buffer == NULL)
  {
    #ifdef ERROR
    fprintf(STDERR, "*** error (cr_rdcleed): allocation error (line_buffer)\n");
    #endif
    exit(1);
  }

  #ifdef CONTROL
  fprintf(STDCTR, "(cr_rdcleed): start reading intensities.\n");
  fprintf(STDCTR, "(cr_rdcleed): %ld bytes for line_buffer.\n", buffer_len);
  #endif

  /* preset some values */
  iv_cur->the_sort = 1;              /* reset sort flag */
  iv_cur->the_equidist = 1;          /* reset equidistance flag */
  iv_cur->dark_eng = F_END_OF_LIST;

  max_int = 0.;
  int_sum = 0.;
  i_eng = 0;
  
  for ( offs = data_offs ;
      ((len = bgets(buffer, offs, buffer_len, line_buffer)) > -1) && 
      (i_eng < n_eng);  
      offs += (long)len, line ++)
  {
    if((line_buffer[0] != '#') && !rf_blank(line_buffer))      /* no comment */
    {
      #ifdef CONTROL
      fprintf(STDCTR, "(cr_rdcleed): i_eng = %d ", i_eng);
      #endif

/************************************************
  Read energy first, then intensities.
************************************************/
      text = read_number(line_buffer, " \t", &(list[i_eng].energy));
      if (text == NULL)
      {
        #ifdef ERROR
        fprintf(STDERR, "*** error (cr_rdcleed): cannot read the energy on line %d of the theoretical input\n", line);
        #endif
        exit(1);
      }
      for (i_beam = 0; i_beam < n_beam; i_beam++)
      {
        text = read_number(text, " \t", &(beam[i_beam].f_val2));
        if (text == NULL) break;
      }

      if (i_beam < n_beam)
      {
        #ifdef ERROR
        fprintf(STDERR, "*** error (cr_rdcleed): "
                "only %d of %d intensities found for energy %.2f\n",
                i_beam, n_beam, list[i_eng].energy);
        #endif
        exit(1);
      }

      if (first_line || (list[i_eng].energy < iv_cur->calc_first_eng)) iv_cur->calc_first_eng = list[i_eng].energy;
      if (first_line || (list[i_eng].energy > iv_cur->calc_last_eng)) iv_cur->calc_last_eng = list[i_eng].energy;
      first_line = 0;

      /* calculate average intensities and check maximum */
      list[i_eng].intens = 0.;
      for(i=0; i < n_beam; i ++)
      {
        list[i_eng].intens += 
            beam[i].f_val1 *        /* scaling factor */
            beam[i].f_val2 ;        /* intensity */
      }

      #ifdef CONTROL
      fprintf(STDCTR, "eng: %f int: %f\n", list[i_eng].energy, 
           list[i_eng].intens);
      #endif

      if ( list[i_eng].intens > max_int )
        max_int = list[i_eng].intens;

/************************************************
 Increment i_eng if integrated intensity is non-zero
************************************************/
      if( cr_beam_exists(&int_sum, list[i_eng].intens) )
      {
        /* check if list is sorted; cr_sort also joins points with the same energy */
        if( (i_eng > 0) && !(list[i_eng].energy > list[i_eng-1].energy) )
         iv_cur->the_sort = 0;

        /* check equidistance */
        if( (i_eng > 1) &&
           (R_fabs((2*list[i_eng-1].energy - 
              list[i_eng].energy - list[i_eng-2].energy)) >  ENG_TOLERANCE ))
        {
          iv_cur->the_equidist = 0;

          #ifdef WARNING
          fprintf(STDWAR, "* warning (cr_rdcleed): "
                  "theor. input is not equidistant (Eng:%.1f)\n", 
                  list[i_eng-1].energy);
          #endif
        }
        i_eng++;
 
      }  /* if beam exists */
      else if (list[i_eng].energy > iv_cur->dark_eng) iv_cur->dark_eng = list[i_eng].energy;
      
    }  /* if *linebuffer != '#' */
    
  }  /* for i_eng */

  if( i_eng < 2 )           /* e.g. a beam which does not emerge */
  {
    #ifdef WARNING
    fprintf(STDWAR, "* warning (cr_rdcleed): "
            "%d non-zero theoretical intensities for \"%s\"\n", i_eng, index_list);
    #endif
    free(line_buffer);
    free(beam);
    if (keep_lost)
    {
      iv_cur->the_leng = 0;
      list[0].energy = F_END_OF_LIST;
      list[0].intens = F_END_OF_LIST;
      return(list);
    }
    free(list);
    return(NULL);
  }

  #ifdef CONTROL
  fprintf(STDCTR,"(cr_rdcleed): 1st/last eng(%d): %.1f/%.1f ",
          i_eng, list[0].energy, list[i_eng-1].energy);
  #endif

/*
 write all available information to structure iv_cur
*/
  iv_cur->the_leng = i_eng;
  iv_cur->the_first_eng = list[0].energy;
  iv_cur->the_last_eng = list[i_eng-1].energy;
  iv_cur->the_max_int = max_int;
 
/*
 Find beam with maximum contribution to average.
 This beam will be used as spot ID.
*/
  iv_cur->spot_id.f_val1 = R_fabs(beam[0].f_val1);
  iv_cur->spot_id.i_val1 = 0;

  for (i_beam=1; i_beam < n_beam; i_beam ++)
  {
    if (R_fabs(beam[i_beam].f_val1) > iv_cur->spot_id.f_val1 )
    {
      iv_cur->spot_id.f_val1 = R_fabs(beam[i_beam].f_val1);
      iv_cur->spot_id.i_val1 = i_beam;
    }
  }
 
  iv_cur->spot_id.index1 = beam[iv_cur->spot_id.i_val1].index1;
  iv_cur->spot_id.index2 = beam[iv_cur->spot_id.i_val1].index2;
  free(beam);

  #ifdef CONTROL
  fprintf(STDCTR,"(cr_rdcleed): spot_id: (%5.2f,%5.2f)\n",
          iv_cur->spot_id.index1, iv_cur->spot_id.index2);
  #endif
  
/*
 set last energy and intensities to termination value
*/
  list[i_eng].energy = F_END_OF_LIST;
  list[i_eng].intens = F_END_OF_LIST;

  free(line_buffer);

  return(list);

}  /* end of function cr_rdcleed */
/********************************************************************/
