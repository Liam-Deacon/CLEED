/*********************************************************************
  GH/28.07.95 
  file contains function:

  leed_inp_leed_read_par
 
CHANGES:

  GH/26.01.95 - Creation: copy from leed_inp_read_bul
  GH/07.03.95 - Add angles of incidence.
  GH/07.07.95 - Read output file.
  GH/28.07.95 - complete redesign.

*********************************************************************/
/**
 * @file linprdpar.c
 * @brief Input: read the parameters which control the program.
 */

#include <ctype.h>
#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "leed.h"
#include "leed_def.h"
#include "read_number.h"


#ifndef WAVE_TOLERANCE         /* should be defined in "leed_def.h" */
#define WAVE_TOLERANCE 1.e-4
#endif

#ifndef R_FOR_LMAX             /* should be defined in "leed_def.h" */
#define R_FOR_LMAX 2.5
#endif

/********************************************************************/

/**
 * @brief Read the real part of the optical potential.
 *
 * There are two forms: "vr: -8.0" is constant, and "vr: rundgren c0 c1 c2 c3" depends on the
 * energy, see leed_vr(). The numbers are in eV. A constant value gets a negative sign. If there
 * are several lines, the last one is used, with a warning.
 *
 * @param[in] text     Text behind "vr:". Its numbers were checked by check_input_line().
 * @param[in,out] par  Bulk parameters. Changed: @c vr (Hartree) and @c vr_energy.
 *
 * @ingroup leed_fn_input
 */
void leed_inp_vr(const char *text, leed_cryst_t *par)
{
const char *next = vr_formula(text);
int i;

 par->vr_energy.lines ++;
#ifdef WARNING
 if (par->vr_energy.lines > 1)
   fprintf(STDWAR, "* warning (leed_inp_vr): \"vr:\" is in the file again. The line before is not used, but this one: vr:%.*s\n",
           (int)strcspn(text, "\r\n"), text);
#endif

 par->vr_energy.used = (next != NULL);
 for (i = 0; (next != NULL) && (i < 4); i ++)
   next = read_number(next, " \t\r\n+-#", par->vr_energy.c + i);
 if (par->vr_energy.used) return;

 (void)read_number(text, " \t\r\n+-#", &(par->vr));
 par->vr /= HART;
 if (par->vr > 0.)
 {
   par->vr = -par->vr;
#ifdef WARNING
   fprintf(STDWAR, "* warning (leed_inp_vr): Vr must be negative, use the negative value of input %.1f\n",
           par->vr*HART);
#endif
 }
}  /* end of function leed_inp_vr */

/**
 * @brief Real part of the optical potential at one energy.
 *
 * @f[ V_r(E) = \max \left( c_0, \; c_1 + \frac{c_2}{\sqrt{E + c_3}} \right) @f]
 *
 * with all numbers in eV and the energy E in vacuum. This form is from J. Rundgren, B. E. Sernelius
 * and W. Moritz, J. Phys. Commun. 5, 105012 (2021), Fig. 2, and older articles which are named there.
 *
 * @param[in] form      How the potential depends on the energy.
 * @param[in] constant  Result if it does not depend on the energy (Hartree).
 * @param[in] energy    Energy in vacuum (Hartree).
 *
 * @return Potential in Hartree. It is negative.
 *
 * @ingroup leed_fn_param
 */
real leed_vr(const leed_vr_t *form, real constant, real energy)
{
real vr;

 if (!form->used) return(constant);
 vr = form->c[1] + form->c[2] / R_sqrt(energy*HART + form->c[3]);
 return( ((vr < form->c[0]) ? form->c[0] : vr) / HART );
}  /* end of function leed_vr */

/**
 * @brief Write the potential to the results file, if it depends on the energy.
 *
 * The line is "#vr " and the text which is behind "vr:" in the input.
 *
 * @param[in] outfile  Results file.
 * @param[in] form     How the potential depends on the energy.
 *
 * @ingroup leed_fn_output
 */
void leed_out_vr(FILE *outfile, const leed_vr_t *form)
{
 if (form->used)
   fprintf(outfile, "#vr rundgren %.10g %.10g %.10g %.10g\n", form->c[0], form->c[1], form->c[2], form->c[3]);
}  /* end of function leed_out_vr */

/**
 * @brief Read the energies, the angles of incidence and other parameters which
 * control the program.
 *
 * Identifiers which are read here:
 *
 * | Input   | Element           | Meaning                                        |
 * |---------|-------------------|------------------------------------------------|
 * | @c ei   | eng_par->ini      | first energy (eV); must be given               |
 * | @c ef   | eng_par->fin      | last energy (eV), default: first energy        |
 * | @c es   | eng_par->stp      | energy step (eV), default 4 eV                 |
 * | @c it   | var_par->theta    | polar angle of incidence (degrees), default 0  |
 * | @c ip   | var_par->phi      | azimuth angle of incidence (degrees), default 0|
 * | @c ep   | var_par->epsilon  | smallest wave amplitude, default 1.e-4         |
 * | @c lm   | var_par->l_max    | largest quantum number l                       |
 * | @c ve   | var_par->vi_exp   | exponent of the imaginary potential, default 0 |
 *
 * The energies are converted to Hartree and the angles to radian. Without @c lm,
 * the value is calculated from the last energy:
 *
 * @f[ l_{max} = R \sqrt{2 E_{fin}} @f]
 *
 * with R = R_FOR_LMAX = 2 Bohr, rounded to the nearest integer, but at least 1.
 *
 * If @c ef is less than @c ei, only the first energy is calculated. If @c es is not
 * greater than 0, the step is the difference between @c ef and @c ei; then only these two
 * energies are calculated. The value of @c ep must be greater than 0 and less than 1,
 * otherwise the program ends.
 *
 * If the potential depends on the energy, @c vr is its lowest value for these
 * energies. The program ends if it is positive or not defined at one of them.
 *
 * The other elements of the structure get these values: a constant @c vr,
 * @c vr_energy and @c vi_pre from the bulk parameters; @c eng_r, @c eng_i,
 * @c eng_v and @c k_in are 0; @c p_tl is NULL.
 *
 * @param[in,out] p_var_par  Parameters which change during the energy loop.
 *                           Allocated if it is NULL.
 * @param[in,out] p_eng_par  Parameters of the energy loop. Allocated if it is NULL.
 * @param[in] bulk_par       Bulk parameters with valid values of @c vr and @c vi:
 *                           leed_inp_read_bul_nd() (or leed_inp_read_bul_sym())
 *                           must be called first.
 * @param[in] in_file        Name of the file.
 *
 * @retval 1  if o.k.
 * @retval 0  if the file cannot be opened (only if EXIT_ON_ERROR is not defined;
 *            otherwise the program ends).
 * @retval -1 if there is no first energy (as above).
 *
 * @ingroup leed_fn_input
 */
int leed_inp_leed_read_par(leed_var_t ** p_var_par,
              leed_energy_t ** p_eng_par, 
              leed_cryst_t * bulk_par,
              char *in_file)
{
leed_var_t *var_par;
leed_energy_t *eng_par;

int i_str;                      /* counter variables */
int second;                     /* second letter of the keyword */
int i_c;                        /* dummy variables */

real faux = 0.;

FILE *inp_stream;
char linebuffer[STRSZ];         /* input buffer */

/********************************************************************
  If *p_var_par or *p_eng_par are NULL: allocate memory.
*********************************************************************/

 if (*p_var_par == NULL) 
 {
#ifdef CONTROL_X
   fprintf(STDCTR,"(leed_inp_leed_read_par): allocate var_par\n");
#endif
   var_par = *p_var_par = 
                (leed_var_t *)leed_need(malloc( sizeof(leed_var_t) ));
 }
 else
   var_par = *p_var_par;

 if (*p_eng_par == NULL) 
 {
   eng_par = *p_eng_par = 
                (leed_energy_t *)leed_need(malloc( sizeof(leed_energy_t) ));
 }
 else
   eng_par = *p_eng_par;

/********************************************************************
  Preset elements of var_par
********************************************************************/

/* not to be read in this function: */
  var_par->eng_r = 0.;
  var_par->eng_i = 0.;
  var_par->eng_v = 0.;

  var_par->vi_pre = bulk_par->vi;
  var_par->vi_exp = 0.;
  var_par->vr     = bulk_par->vr;
  var_par->vr_energy = bulk_par->vr_energy;

  for( i_c = 0; i_c <=3; i_c ++)
    var_par->k_in[i_c] = 0.;

  var_par->p_tl = NULL;

/* to be read in this function: */
  var_par->theta = var_par->phi = 0.;
  var_par->epsilon = WAVE_TOLERANCE;
  var_par->l_max = 0;

  eng_par->ini = eng_par->fin = 0.;
  eng_par->stp = 4./HART;
  
/********************************************************************
  START INPUT
  Open and Read input file
********************************************************************/
 if( (inp_stream = fopen(in_file, "r")) == NULL) 
 {
#ifdef ERROR
   fprintf(STDERR,
  " *** error (leed_inp_leed_read_par): could not open file \"%s\"\n",in_file);
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(0);
#endif
 } 

#ifdef CONTROL
 fprintf(STDCTR,"(leed_inp_leed_read_par): Reading file \"%s\"\n",in_file);
#endif


 
 while ( next_input_line(linebuffer, STRSZ, inp_stream, in_file) != NULL) 
 {
#ifdef CONTROL_X
   fprintf(STDCTR,"%s", linebuffer);
#endif

   /* find first non blank character */
   i_str = 0;
   /* second letter, but not of longer words like "ipt" */
   second = (strcspn(linebuffer, ":") == 2) ? tolower((unsigned char)linebuffer[1]) : 0;
   switch( *(linebuffer+i_str) )
   {
     case ('e'): case ('E'):
   /*********************************** 
     ei, ef, es: input of energy parameters
                 initial, final energy and energy step
     ep: epsilon
   ***********************************/
     {
       switch( second )
       {
         case('f'): {
#ifdef REAL_IS_DOUBLE
           sscanf(linebuffer+i_str+3 ,"%lf", &faux);
#endif
#ifdef REAL_IS_FLOAT
           sscanf(linebuffer+i_str+3 ,"%f", &faux);
#endif
           eng_par->fin = faux/HART;
           break; }

         case('i'): {
#ifdef REAL_IS_DOUBLE
           sscanf(linebuffer+i_str+3 ,"%lf", &faux);
#endif
#ifdef REAL_IS_FLOAT
           sscanf(linebuffer+i_str+3 ,"%f", &faux);
#endif
           eng_par->ini = faux/HART;
           break; }

         case('p'): {
#ifdef REAL_IS_DOUBLE
           sscanf(linebuffer+i_str+3 ,"%lf", &(var_par->epsilon) );
#endif
#ifdef REAL_IS_FLOAT
           sscanf(linebuffer+i_str+3 ,"%f", &(var_par->epsilon) );
#endif
           break; }

         case('s'): {
#ifdef REAL_IS_DOUBLE
           sscanf(linebuffer+i_str+3 ,"%lf", &faux);
#endif
#ifdef REAL_IS_FLOAT
           sscanf(linebuffer+i_str+3 ,"%f", &faux);
#endif
           eng_par->stp = faux/HART;
           break; }
       }

       break;
     } /* case 'e' */

     case ('i'): case ('I'):
   /***********************************
     input of angles of incidence 
     (theta, phi)
   ***********************************/
     {
       switch( second )
       {
         case('t'): {
#ifdef REAL_IS_DOUBLE
           sscanf(linebuffer+i_str+3 ,"%lf", &faux);
#endif
#ifdef REAL_IS_FLOAT
           sscanf(linebuffer+i_str+3 ,"%f", &faux);
#endif
           var_par->theta = DEG_TO_RAD * faux;
           break; }
         case('p'): {
#ifdef REAL_IS_DOUBLE
           sscanf(linebuffer+i_str+3 ,"%lf", &faux);
#endif
#ifdef REAL_IS_FLOAT
           sscanf(linebuffer+i_str+3 ,"%f", &faux);
#endif
           var_par->phi = DEG_TO_RAD * faux;
           break; }
       } /* switch */
       break;
     } /* case 'i' */

     case ('l'): case ('L'):
   /***********************************
     input of file names
   ***********************************/
     {
       switch( second )
       {
         case('m'): {
           sscanf(linebuffer+i_str+3 ,"%d", &(var_par->l_max) );
           break; }
       }
       break;
     } /* case 'l' */

     case ('v'): case ('V'):
   /***********************************
     input of exponent for imag. 
     part of opt. potential
   ***********************************/
     {
       switch( second )
       {
         case('e'): {
#ifdef REAL_IS_DOUBLE
           sscanf(linebuffer+i_str+3 ,"%lf", &(var_par->vi_exp));
#endif
#ifdef REAL_IS_FLOAT
           sscanf(linebuffer+i_str+3 ,"%f", &(var_par->vi_exp));
#endif
           break; }
           
       }

     } /* case 'l' */


   /***********************************
     ignored lines:
   ***********************************/

     case ('#'): case ('\n'): case('\r'):
   /***********************************
     comments not to be stored and
     new line characters
   ***********************************/

     case ('a'): case ('A'):
     case ('b'): case ('B'):
     case ('c'): case ('C'):
     case ('m'): case ('M'):
     case ('p'): case ('P'):
     case ('s'): case ('S'):
   /***********************************
     identifiers for leed_inp_read_bul and 
     leed_read_overlayer
   ***********************************/
     { break; }

     default:
   /***********************************
     default: print warning for not
              recognized key words
   ***********************************/
     {
#ifdef WARNING
       fprintf(STDWAR,
  "* warning (leed_inp_leed_read_par): could not interpret line: \n\t%s\t(in file \"%s\")\n",
   linebuffer, in_file);
#endif
       break;
     }
   }   /* switch linebuffer */
 }     /* while .... */

 fclose(inp_stream);

/************************************************************************
  END OF INPUT
  Start controlling and processing input data.
*************************************************************************/

/************************************************************************
  ENERGIES:
  - error message if eng_par->ini <= 0.
  - warning if eng_par->fin <= eng_par->ini => only 1 energy step.
  - warning if eng_par->stp <= 0. => only 1 energy step.
*************************************************************************/

 if (eng_par->ini <= 0.)
 {
#ifdef ERROR
   fprintf(STDERR,
     "*** error (leed_inp_leed_read_par): no initial energy available (Eini = %.1f)\n", 
     eng_par->ini * HART);
#endif
#ifdef EXIT_ON_ERROR
   exit(1);
#else
   return(-1);
#endif
 }

 if (eng_par->fin <= eng_par->ini)
 {
#ifdef WARNING
   fprintf(STDWAR, 
     "* warning (leed_inp_leed_read_par): final energy (%.1f) <= initial energy (%.1f)\n",
     eng_par->fin * HART, eng_par->ini * HART);
   fprintf(STDWAR, 
     "*         only one energy step will be performed.\n");
#endif
   eng_par->fin = eng_par->ini;
 }

 if (eng_par->stp <= 0.)
 {
#ifdef WARNING
   fprintf(STDWAR, 
     "* warning (leed_inp_leed_read_par): energy <= 0. (%.1f)\n", eng_par->stp * HART);
   fprintf(STDWAR, 
     "*         only one energy step will be performed.\n");
#endif
   eng_par->stp = eng_par->fin - eng_par->ini;
 }

#ifdef CONTROL
fprintf(STDCTR,
 "******************************(leed_inp_leed_read_par)*****************************\n");
   fprintf(STDCTR,"energy loop:\n");
   fprintf(STDCTR,"\tstart:\t%.1f eV\n",eng_par->ini * HART);
   fprintf(STDCTR,"\tend:\t%.1f eV\n",eng_par->fin * HART);
   fprintf(STDCTR,"\tstep:\t%.1f eV\n",eng_par->stp * HART);
#endif

/************************************************************************
  LMAX
  - warning if var_par->l_max = 0 => calculate l_max = k_max * R
*************************************************************************/

 if (var_par->l_max <= 0)
 {
#ifdef WARNING
   fprintf(STDWAR,
"* warning (leed_inp_leed_read_par): l_max = %d <= 0\n", var_par->l_max);
#endif
   faux = R_sqrt(2. * eng_par->fin) * R_FOR_LMAX;
   var_par->l_max = MAX(1, (int)R_nint(faux));   /* needed by composite layers */
#ifdef WARNING
   fprintf(STDWAR,
"*         calculate value %d from Efin = %.1f eV and assumed Rmax = %.1f A.\n",
     var_par->l_max, eng_par->fin * HART, R_FOR_LMAX * BOHR);
#endif
 }

/************************************************************************
  Check ep: the cutoff radii are proportional to log(epsilon). The result is
  wrong for ep >= 1. A frequent reason is an exponent which C does not know:
  "1.d-4" is read as 1.
*************************************************************************/

 if ( !((var_par->epsilon > 0.) && (var_par->epsilon < 1.)) )
 {
#ifdef ERROR
   fprintf(STDERR,
     "*** error (leed_inp_leed_read_par): ep = %g must be between 0 and 1 (for example 1.e-4)\n",
     var_par->epsilon);
#endif
   exit(1);
 }

/************************************************************************
  Potential which depends on the energy: it always rises or always falls, so
  the lowest value is at the first or at the last energy.
*************************************************************************/

 if (var_par->vr_energy.used)
 {
   const real first = leed_vr(&var_par->vr_energy, 0., eng_par->ini);
   const real last  = leed_vr(&var_par->vr_energy, 0., leed_energy_last(eng_par));

   if ( !(eng_par->ini*HART + var_par->vr_energy.c[3] > 0.) || !(first <= 0.) || !(last <= 0.) )
   {
#ifdef ERROR
     fprintf(STDERR,
       "*** error (leed_inp_leed_read_par): vr: rundgren %g %g %g %g is not a negative potential for all energies "
       "from %.1f to %.1f eV. It is the larger one of c0 and c1 + c2 / sqrt(E + c3)\n",
       var_par->vr_energy.c[0], var_par->vr_energy.c[1], var_par->vr_energy.c[2], var_par->vr_energy.c[3],
       eng_par->ini*HART, leed_energy_last(eng_par)*HART);
#endif
     exit(1);
   }
   var_par->vr = MIN(first, last);
   fprintf(STDCTR, "(leed_inp_leed_read_par): vr depends on the energy: %.2f eV at %.1f eV, %.2f eV at %.1f eV\n",
           first*HART, eng_par->ini*HART, last*HART, leed_energy_last(eng_par)*HART);
 }

/************************************************************************
  Write eng_par and var_par back to their pointers and return.
*************************************************************************/

#ifdef CONTROL
   fprintf(STDCTR,"\nparameter structure:\n");
   fprintf(STDCTR,"\tvr:\t%.2f eV,\tvi:\t%.2f eV (pref), (expt: %.2f)\n", 
           var_par->vr*HART, var_par->vi_pre*HART, var_par->vi_exp);
   fprintf(STDCTR,"\ttheta:\t%.1f deg,\tphi:\t%.1f deg\n",
           var_par->theta*RAD_TO_DEG, var_par->phi*RAD_TO_DEG);
   fprintf(STDCTR,"\teps:\t%.1e,\tl_max:\t%d\n",
           var_par->epsilon, var_par->l_max);
fprintf(STDCTR,
 "******************************(leed_inp_leed_read_par)*****************************\n");
#endif

  *p_eng_par = eng_par;
  *p_var_par = var_par;
  return(1);
}  /* end of function (leed_inp_leed_read_par) */
