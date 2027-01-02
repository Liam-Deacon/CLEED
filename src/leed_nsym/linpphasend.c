/**********************************************************************
  GH/15.07.03
  file contains function:

  leed_update_phase
   Update the number of phase shifts.
  leed_leed_inp_phase_nd
   Read phase shifts from an input file and store them.
  leed_inp_mixed
   Store a mixed site.

Changes:

  GH/04.07.94 - Creation
  GH/19.01.95 - add eng_max and eng_min
  GH/08.08.95 - update i_phase
  GH/02.09.97 - Set input path by environment variable CLEED_PHASE
                (makes PHASE_PATH obsolete)
  WB/26.02.98 - Correct control output
  GH/03.05.00 - extend list of parameters for leed_leed_inp_phase: t_type
  GH/15.07.03 - fix bug in energy scaleing factor for Ry (was 2./HART, now 2.).

*********************************************************************/
/**
 * @file linpphasend.c
 * @brief Input: read phase shifts.
 */

#include <limits.h>
#include <math.h>
#include <malloc.h>
#include <stdio.h>
#include <strings.h>
#include <string.h>
#include <stdlib.h>

#include "leed.h"
#include "leed_def.h"


#ifndef GEO_TOLERANCE          /* should be defined in "leed_def.h" */
#define GEO_TOLERANCE 0.0001                /* ca. 0.00005 A */
#endif

#ifdef __STRICT_ANSI__
/**
 * @brief Copy a string into new memory.
 *
 * Replacement for systems without this function: strdup is not standard C (it is
 * POSIX).
 *
 * @param[in] str  String to be copied.
 *
 * @return Copy of the string, to be freed by the caller; NULL if there is no
 *         memory.
 */
char *strdup(const char *str)
{
    size_t n = strlen(str) + 1;
    char *dup = malloc(n);
    if(dup) memcpy(dup, str, n);
    return dup;
}
#endif

/** A larger change of a phase shift (radian) from one energy to the next can be a jump by a multiple of pi, see
    remove_jumps. The fastest real change in data/phase is 2.2 (a resonance of copper). The smallest jump is 2.4. */
#define PHASE_JUMP (0.75 * PI)

static int i_phase = 0;      /* number of atom types */

/********************************************************************/

/**
 * @brief Set the number of phase shift sets which are already stored.
 *
 * @param[in] n  New number of sets.
 *
 * @return The new number, i.e. the argument.
 *
 * @see leed_leed_inp_phase_nd()
 *
 * @ingroup leed_fn_input
 */
int leed_update_phase( int n)
{
  i_phase = n;
  return(i_phase);
} /* end of function leed_update_phase */

/********************************************************************/

/**
 * @brief Read the phase shifts of one energy from a line.
 *
 * The numbers may follow each other without a blank ("0.1000-0.2000", FORTRAN
 * format of the input files of Van Hove and Tong). They can have exponents with E
 * or D. Missing or unreadable values are set to 0.
 *
 * @param[in,out] line  Line of the file. It is modified.
 * @param[in]  nl       Number of phase shifts to be read.
 * @param[out] pshift   Phase shifts, @p nl values.
 *
 * @return Number of missing or unreadable values.
 *
 * @ingroup leed_fn_input
 */
int leed_read_phase_row(char *line, int nl, real *pshift)
{
int i, n_missing;
char *str, *next;

 for(str = line; *str != '\0'; str ++)
   if( (*str == 'D') || (*str == 'd') ) *str = 'E';

 for(str = line, n_missing = 0, i = 0; i < nl; i ++, str = next)
 {
   pshift[i] = (real)strtod(str, &next);
   if(next == str)
   {
     n_missing ++;
     next += strspn(next, " \t-");
   }
   next += strcspn(next, " \t\r\n-");             /* e.g. a comma */
 }

 return(n_missing);
} /* end of function leed_read_phase_row */

/********************************************************************/

/**
 * @brief Remove jumps by multiples of pi between two energies of a table.
 *
 * The scattering only depends on exp(2 i delta), so delta + pi is the same phase shift.
 * Many programs only write values between -pi/2 and pi/2, where the last value before a
 * jump and the first one behind it are nearly the same. But an interpolation between
 * them would go through all other phase shifts. The values without a jump in front of
 * them do not change.
 *
 * - A fall by more than PHASE_JUMP is always a jump: a phase shift cannot fall so fast
 *   (d delta / dk > -R, E. P. Wigner, Phys. Rev. 98 (1955) 145).
 * - A rise by more than PHASE_JUMP can also be a sharp resonance. It is a jump if the
 *   phase shift falls around it, i.e. if the sum of the steps before and behind it is
 *   negative. Otherwise nothing changes, and there is a warning.
 *
 * @param[in,out] phs   Table with energies and phase shifts.
 * @param[in] filename  Name for the warnings.
 *
 * @ingroup leed_fn_input
 */
static void remove_jumps(leed_phs_t *phs, const char *filename)
{
const int nl = phs->lmax + 1;
int i_eng, l;
int n_jumps = 0, n_rises = 0;

 for(l = 0; l < nl; l ++)
 {
   real before = phs->pshift[l];                        /* as in the file */
   real step_before = 0.;
   real turns = 0.;

   for(i_eng = 1; i_eng < phs->neng; i_eng ++)
   {
     real *value = phs->pshift + i_eng*nl + l;
     const real step = *value - before;
     const real step_behind = (i_eng + 1 < phs->neng) ? value[nl] - *value : 0.;
     const int falls = step_before + step_behind < 0.;

     before = *value;
     step_before = step;
     if((step > PHASE_JUMP) && !falls)
     {
#ifdef WARNING
       if(n_rises == 0) fprintf(STDWAR,
         "* warning (leed_leed_inp_phase): a phase shift rises by more than 3/4 pi between two energies in file \"%s\". "
         "This looks like a resonance, use smaller energy steps\n     (first rise: l = %d, %.1f to %.1f eV)\n", filename, l,
         phs->energy[i_eng-1]*HART, phs->energy[i_eng]*HART);
#endif
       n_rises ++;
     }
     else if(R_fabs(step) > PHASE_JUMP)
     {
       turns -= floor(step / PI + 0.5);
#ifdef WARNING
       if(n_jumps == 0) fprintf(STDWAR,
         "* warning (leed_leed_inp_phase): phase shifts which jump by a multiple of pi between two energies are joined "
         "in file \"%s\"\n     (first jump: l = %d, %.1f to %.1f eV)\n", filename, l,
         phs->energy[i_eng-1]*HART, phs->energy[i_eng]*HART);
#endif
       n_jumps ++;
     }
     if(turns != 0.) *value += turns * PI;
   }
 }
} /* end of function remove_jumps */

/* Add an element with zeros to the list of phase shifts, and return its number */
static int new_set(leed_phs_t **p_phs_shifts)
{
 *p_phs_shifts = (leed_phs_t *)leed_need(realloc(
                  *p_phs_shifts, (i_phase + 2) * sizeof(leed_phs_t) ));
 memset(*p_phs_shifts + i_phase, 0, sizeof(leed_phs_t));

 i_phase ++;
 (*p_phs_shifts + i_phase)->lmax = I_END_OF_LIST;             /* end of the list */
 return(i_phase - 1);
} /* end of function new_set */

/* A line includes its newline, if present. 1 MiB allows 32768 fields of 32
   bytes, far beyond bundled tables (maximum lmax 16), without unbounded input. */
#define PHASE_LINE_MAX (1024u * 1024u)

/* Read a bounded line into *line, which grows. NULL only at EOF. */
static char *read_line(char **line, size_t *size, FILE *stream, const char *filename)
{
size_t n = 0;
int c = 0;

 while( (c != '\n') && ((c = getc(stream)) != EOF) )
 {
   if(c == 0 || c == 0x1a)
   {
     fprintf(stderr, " *** error (leed_leed_inp_phase): invalid byte 0x%02x in file \"%s\"\n", c, filename);
     exit(1);
   }
   if(n == PHASE_LINE_MAX)
   {
     fprintf(stderr, " *** error (leed_leed_inp_phase): line too long in file \"%s\" (limit %u bytes including newline)\n",
             filename, PHASE_LINE_MAX);
     exit(1);
   }
   if(n + 2 > *size)                                 /* this character and the final zero */
   {
     size_t next = 2 * *size + STRSZ;
     *size = (next > PHASE_LINE_MAX + 1u) ? PHASE_LINE_MAX + 1u : next;
     *line = (char *)leed_need(realloc(*line, *size));
   }
   (*line)[n ++] = (char)c;
 }
 if(ferror(stream))
 {
   fprintf(stderr, " *** error (leed_leed_inp_phase): read error in file \"%s\"\n", filename);
   exit(1);
 }
 if(n == 0) return(NULL);
 (*line)[n] = '\0';
 return(*line);
} /* end of function read_line */

/*======================================================================*/

/**
 * @brief Read phase shifts from a file and add them to the list of phase shifts.
 *
 * If the list already contains a set with the same file name, the same @p t_type and
 * the same values dr[1], dr[2] and dr[3] (within GEO_TOLERANCE), no new set is stored
 * and the index of the old one is returned. dr[0] is not compared.
 *
 * The first line of the file, after comment lines which start with "#", contains the
 * number of energies, the largest l and the unit of the energies: "eV", "Ry", or
 * Hartree without a unit. Two lines follow for each energy: the energy, and the phase
 * shifts for l = 0, 1, ... in radian. The energies must increase, which is not checked
 * here. They are converted to Hartree. Jumps by a multiple of pi between two energies
 * are removed, with a warning (remove_jumps). The value for energy number i and quantum
 * number l is stored as
 *
 * @code
 * pshift[i * (lmax + 1) + l]
 * @endcode
 *
 * The list ends with an element with @c lmax = I_END_OF_LIST.
 *
 * @param[in] phaseinp  Full path of the phase shift file if the name starts with
 *                      "/". Otherwise a name for the type of atom: the file is
 *                      then "name.phs" in the directory which is given by the
 *                      environment variable CLEED_PHASE.
 * @param[in] dr        Thermal vibrations: dr[0] is the mean square displacement
 *                      in Bohr^2, which is used for T_DIAG; dr[1], dr[2] and dr[3]
 *                      are the root mean square displacements in x, y and z in Bohr,
 *                      which are used for T_NOND. They must also be set for T_DIAG,
 *                      because they decide if an old set is used again.
 * @param[in] t_type    Type of the scattering matrix: T_DIAG (diagonal) or T_NOND
 *                      (not diagonal, for anisotropic vibrations).
 * @param[in,out] p_phs_shifts  Address of the pointer to the list of phase shifts. If
 *                      the pointer is NULL, a new list is started.
 *
 * @return Index of the set in the list (0 is the first one). This is the number
 *         which the atoms get as their type.
 *
 * @note The program ends if the file cannot be opened, if the name does not start with
 *       "/" and CLEED_PHASE is not set, if the name or the first line is not valid, if
 *       there is something else in the place of an energy, or if there are no phase
 *       shifts at all. If the table ends too early, the function prints a warning and
 *       uses the energies which are complete. Missing phase shifts are set to 0, also
 *       with a warning.
 *
 * @ingroup leed_fn_input
 */
int leed_leed_inp_phase_nd( char * phaseinp, real * dr, int t_type, 
                 leed_phs_t **p_phs_shifts )
{
FILE *inp_stream;

char filename[STRSZ];
char *linebuffer = NULL;      /* the present line of the file */
size_t size = 0;
char eng_type[STRSZ];
char *line;

leed_phs_t *phs_shifts;

int i;
int i_eng;
char *str;
int n_missing;                /* No. of phase shifts missing in the file */

int neng, lmax, nl;          /* neng = No. of energies to be read
                                lmax = max. quantum number;
                                nl   = No. of phase shifts = lmax + 1
                             */

real eng_scale;

/***********************************************************************
  Create name of input file:
  - If phaseinp is a full path (starting with '/'), this is used as 
    name of the input file.
  - Otherwise the filename is put together from CLEED_PHASE, phaseinp
    and the extension '.phs'.
  - Check whether environment variable CLEED_PHASE exists at all.
***********************************************************************/

 if( *phaseinp != '/')
 {
   if(getenv("CLEED_PHASE") == NULL)
   {
#ifdef ERROR
     fprintf(STDERR,
     " *** error (leed_leed_inp_phase): environment variable CLEED_PHASE not defined\n");
#endif
     exit(1);
   }
   i = snprintf(filename, STRSZ, "%s/%s.phs",getenv("CLEED_PHASE"),phaseinp);
 }
 else
   i = snprintf(filename, STRSZ, "%s", phaseinp);

 if( (i < 0) || (i >= STRSZ) )
 {
#ifdef ERROR
   fprintf(STDERR,
   " *** error (leed_leed_inp_phase): name of phase shift file is too long: \"%s\"\n",
   phaseinp);
#endif
   exit(1);
 }

 if(*p_phs_shifts == NULL) i_phase = 0;     /* start of a new list */

/* 
  Compare filename, dr, and t_type with previous phaseshifts. Return the 
  corresponding phase shift number if the same combination has already 
  been read.
*/
 for(i=0; i< i_phase; i++)
   if( ( (*p_phs_shifts + i)->mix == NULL )                           &&
       (!strcmp( (*p_phs_shifts + i)->input_file, filename) )         &&
       ( R_fabs(dr[1] - (*p_phs_shifts + i)->dr[1]) < GEO_TOLERANCE ) &&
       ( R_fabs(dr[2] - (*p_phs_shifts + i)->dr[2]) < GEO_TOLERANCE ) &&
       ( R_fabs(dr[3] - (*p_phs_shifts + i)->dr[3]) < GEO_TOLERANCE ) &&
       ( t_type == (*p_phs_shifts + i)->t_type ) 
     )
   {
     return(i); 
   }

 i = new_set(p_phs_shifts);
 phs_shifts = *p_phs_shifts + i;

/* write dr and t_type to phs_shifts */
 for(i=0; i<=3; i++) phs_shifts->dr[i] = dr[i];
 phs_shifts->t_type = t_type;

/********************************************************************
  Open and Read input file for a new set of phase shifts
********************************************************************/

#ifdef CONTROL
 fprintf(STDCTR,"(leed_leed_inp_phase): Reading file \"%s\", i_phase = %d\n", 
         filename, i_phase-1);
#endif

/*
  Open input file.
  Copy the full filename into phs_shifts->input_file.
*/

 if( (inp_stream = fopen(filename, "rb")) == NULL)
 {
#ifdef ERROR
   fprintf(STDERR,
  " *** error (leed_leed_inp_phase): could not open file \"%s\"%s%s\n", filename,
   strcmp(phaseinp, "vacancy") ? "" : ". Write vacancy*1 for an empty site",
   (*phaseinp != '/') ? ". The environment variable CLEED_PHASE sets this folder" : "");
#endif
   exit(1);
 }

 phs_shifts->input_file = leed_need(strdup(filename));

/********************************************************************
  Read the first line of the input file which contains the number of 
  energies to be read in (neng) and the maximum phase shift quantum 
  number (lmax).
********************************************************************/

/* read comment lines */
 while( ((line = read_line(&linebuffer, &size, inp_stream, filename)) != NULL) &&
        (*line == '#') );

 *eng_type = '\0';            /* units are optional */

 if ( line == NULL)           /* EOF found */
 {
#ifdef ERROR
   fprintf(STDERR,
   " *** error (leed_leed_inp_phase): unexpected EOF found while reading file \"%s\"\n",
   filename);
#endif
   exit(1);
 }
 else if( (sscanf(linebuffer, "%d %d %255s", &neng, &lmax, eng_type) < 2) ||
          (neng < 1) || (lmax < 0) || (lmax == INT_MAX) ||
          (neng > INT_MAX / (lmax + 1)) )
 {
#ifdef ERROR
   fprintf(STDERR,
   " *** error (leed_leed_inp_phase): improper input line in file \"%s\":\n%s",
   filename, linebuffer);
#endif
   exit(1);
 }

/* 
  Define energy scale according to eng_type. The default is 
  input in Hartree units (27.18 eV)
*/
 if( !strncmp(eng_type,"eV",2) || !strncmp(eng_type,"EV",2) )
 {
   eng_scale = 1./HART;
#ifdef CONTROL
   fprintf(STDCTR,"(leed_leed_inp_phase): Energy input in eV\n");
#endif
 }
 else if( !strncmp(eng_type,"Ry",2) || !strncmp(eng_type,"RY",2) )
 {
   eng_scale = 0.5;
#ifdef CONTROL
   fprintf(STDCTR,"(leed_leed_inp_phase): Energy input in Rydberg (13.59 eV)\n");
#endif
 }
 else 
 {
   eng_scale = 1.;
#ifdef CONTROL
   fprintf(STDCTR,"(leed_leed_inp_phase): Energy input in Hartree (27.18 eV)\n");
#endif
 }
  

/******************************************************************** 
  Read energies and phase shifts. 
  Find max and min energy
********************************************************************/

 phs_shifts->lmax = lmax;
 nl = lmax + 1;

 phs_shifts->energy = (real *)malloc( (size_t)neng * sizeof(real) );
 phs_shifts->pshift = (real *)malloc( (size_t)neng * nl * sizeof(real) );
 if( (phs_shifts->energy == NULL) || (phs_shifts->pshift == NULL) )
 {
#ifdef ERROR
   fprintf(STDERR," *** error (leed_leed_inp_phase): allocation error\n");
#endif
   exit(1);
 }
 
 
 n_missing = 0;
 for( i_eng = 0; i_eng < neng; i_eng ++)
 {
   do                                                  /* skip blank lines */
     str = read_line(&linebuffer, &size, inp_stream, filename);
   while( (str != NULL) && (linebuffer[strspn(linebuffer, " \t\r\n")] == '\0') );
   if(str == NULL) break;

   phs_shifts->energy[i_eng] = (real)strtod(linebuffer, &str);
   if(str == linebuffer)
   {
#ifdef ERROR
     fprintf(STDERR,
     " *** error (leed_leed_inp_phase): energy No. %d expected in file \"%s\":\n     %s",
     i_eng + 1, filename, linebuffer);
#endif
     exit(1);
   }
   phs_shifts->energy[i_eng] *= eng_scale;

   if( read_line(&linebuffer, &size, inp_stream, filename) == NULL) break;
   i = leed_read_phase_row(linebuffer, nl, phs_shifts->pshift + i_eng*nl);
   if(i == nl) break;                            /* no phase shifts at all */
   n_missing += i;

   if (i_eng == 0) phs_shifts->eng_min = phs_shifts->energy[i_eng];
   phs_shifts->eng_max = phs_shifts->energy[i_eng];
 }
 
 phs_shifts->neng = i_eng;
 fclose(inp_stream);
 free(linebuffer);

 if(i_eng == 0)
 {
#ifdef ERROR
   fprintf(STDERR,
   " *** error (leed_leed_inp_phase): no phase shifts found in file \"%s\"\n",
   filename);
#endif
   exit(1);
 }
 remove_jumps(phs_shifts, filename);

#ifdef WARNING
 if(n_missing > 0)
 {
   fprintf(STDWAR,
   " *** warning (leed_leed_inp_phase): %d phase shifts missing in file \"%s\"\n",
   n_missing, filename);
   fprintf(STDWAR,"     (lmax = %d): set to 0.\n", lmax);
 }
#endif

#ifdef CONTROL
 fprintf(STDCTR,"(leed_leed_inp_phase): Number of energies = %d, lmax = %d\n",
         phs_shifts->neng, phs_shifts->lmax);
 fprintf(STDCTR,"\n\t  E(H)");
 for(i=0; i<nl; i++) fprintf(STDCTR,"\t  l=%2d",i); 
 fprintf(STDCTR,"\n\n");

 for(i_eng = 0; i_eng < phs_shifts->neng; i_eng ++)
 {
   fprintf(STDCTR,"\t%7.4f", phs_shifts->energy[i_eng]);
   for(i=0; i<nl; i++) 
   {
     if( ! IS_EQUAL_REAL(phs_shifts->pshift[i_eng*nl+i], 0.0))
       fprintf(STDCTR,"\t%7.4f", phs_shifts->pshift[i_eng*nl+i]);
     else
       fprintf(STDCTR,"\t   --  ");
   }
   fprintf(STDCTR,"\n");
 }
 fprintf(STDCTR,"\n");
#endif

#ifdef WARNING
 if(phs_shifts->neng != neng)
 {
   fprintf(STDWAR,
   " *** warning (leed_leed_inp_phase): table ends before all phase shifts were read:\n");
   fprintf(STDWAR,
   "     expected energies: %3d, found: %3d, file: %s\n", 
   neng, phs_shifts->neng, filename);
 }
#endif

 return(i_phase - 1);
} /* end of function leed_leed_inp_phase */

/*======================================================================*/

/* for qsort: the sequence of the sets */
static int compare_sets(const void *a, const void *b)
{
 return( ((const leed_mix_t *)a)->set - ((const leed_mix_t *)b)->set );
} /* end of function compare_sets */

/**
 * @brief Add a mixed site to the list of phase shifts.
 *
 * Its scattering matrix is the average of those of its elements, weighted with the
 * concentrations (average t matrix), see leed_par_average_tl(). Elements with the same
 * set are added together, and the sum of all concentrations is set to 1. If the list
 * already has a site with the same elements and concentrations, in any sequence, its
 * number is returned.
 *
 * @param[in] name    Text of the input, for messages.
 * @param[in,out] mix The elements: number of the set, or -1 for a vacancy, and the
 *                    concentration. The function keeps this memory (from malloc).
 * @param[in] n       Number of the elements.
 * @param[in] t_type  T_DIAG or T_NOND, the same for all elements.
 * @param[in,out] p_phs_shifts  Address of the list of phase shifts, which already has
 *                    the sets of the elements.
 *
 * @return Number of the set in the list, the type of the atoms.
 *
 * @ingroup leed_fn_input
 */
int leed_inp_mixed(const char *name, leed_mix_t *mix, int n, int t_type, leed_phs_t **p_phs_shifts)
{
int i, i_set, n_mix;
real sum;
leed_phs_t *site;

 if(*p_phs_shifts == NULL) i_phase = 0;     /* start of a new list: there are only vacancies */

 for(sum = 0., i = 0; i < n; i++) sum += mix[i].part;
 qsort(mix, (size_t)n, sizeof(leed_mix_t), compare_sets);

/* leave out the vacancies, and add equal elements */
 for(n_mix = 0, i = 0; i < n; i++)
 {
   if(mix[i].set < 0) continue;
   if( (n_mix > 0) && (mix[n_mix-1].set == mix[i].set) ) mix[n_mix-1].part += mix[i].part;
   else mix[n_mix++] = mix[i];
 }
 for(i = 0; i < n_mix; i++) mix[i].part /= sum;

/* is there already such a site? */
 for(i_set = 0; i_set < i_phase; i_set++)
 {
   site = *p_phs_shifts + i_set;
   if( (site->mix == NULL) || (site->n_mix != n_mix) || (site->t_type != t_type) ) continue;
   for(i = 0; (i < n_mix) && (site->mix[i].set == mix[i].set) && IS_EQUAL_REAL(site->mix[i].part, mix[i].part); i++)
   { ; }
   if(i == n_mix)
   {
     free(mix);
     return(i_set);
   }
 }

 i_set = new_set(p_phs_shifts);
 site = *p_phs_shifts + i_set;
 site->t_type = t_type;
 site->input_file = leed_need(strdup(name));
 site->n_mix = n_mix;
 site->mix = mix;
 for(i = 0; i < n_mix; i++) site->lmax = MAX(site->lmax, (*p_phs_shifts + mix[i].set)->lmax);

 return(i_set);
} /* end of function leed_inp_mixed */
