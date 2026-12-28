/*********************************************************************
  One line for an atom ("pb:" or "po:") in the input files of the LEED programs
*********************************************************************/
/**
 * @file linpatom.c
 * @brief Input: position, phase shifts and vibrations of one atom.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "leed.h"
#include "leed_def.h"
#include "mixed_site.h"

#ifndef SQRT3
#define SQRT3   1.73205080756887729352   /* sqrt(3) */
#endif

/********************************************************************/

static void read_line(const char *text, int nsym, leed_atom_t *atom, real *temp, char *phaseinp, real *vaux);

/**
 * @brief Read the line of an atom, and the files with its phase shifts.
 *
 * Behind the name of the phase shifts and the position (Angstrom), the line has one of
 * these keywords for the thermal vibrations. Without keyword, the atom does not move.
 *
 * - @c dr1: root mean square displacement (Angstrom);
 * - @c dr3: the same for x, y and z, only the average is used (diagonal t matrix);
 * - @c nd3: the same with different vibrations in x, y and z (t matrix which is not
 *   diagonal, only without symmetry);
 * - @c dmt: Debye temperature (K), mass, and temperature (K). Without temperature,
 *   that of the atom before is used.
 *
 * If the name has the form "Cu_BVH*0.3+Ni_BVH*0.7", this is a mixed site: 30 % of the
 * atoms are of the first kind, 70 % of the second kind. "vacancy" is no atom. Several
 * numbers with "/" between them, "dr1 0.05/0.06", are the vibrations of each element.
 *
 * @param[in] text     The line behind the keyword "pb:" or "po:".
 * @param[in] nsym     1 for cleed_nsym, 0 for cleed_sym, which has no @c nd3.
 * @param[out] atom    Position in Bohr, number of the phase shifts (@c type), and
 *                     @c t_type.
 * @param[in,out] temp Temperature (K).
 * @param[in,out] p_phs_shifts  List of phase shifts, see leed_leed_inp_phase_nd().
 *
 * @note The program ends if cleed_sym finds @c nd3, or if the phase shifts cannot be
 *       read. The numbers of the line must be checked before, see read_number.h.
 *
 * @ingroup leed_fn_input
 */
void leed_inp_atom(const char *text, int nsym, leed_atom_t *atom, real *temp, leed_phs_t **p_phs_shifts)
{
char phaseinp[STRSZ];
char line[STRSZ];
real dr[4];
mixed_element_t element;
leed_mix_t *mix;
const char *next;
int k, n;

 text += strspn(text, " \t");
 if( !is_mixed_site(text) )
 {
   read_line(text, nsym, atom, temp, phaseinp, dr);
   atom->type = leed_leed_inp_phase_nd(phaseinp, dr, atom->t_type, p_phs_shifts);
   return;
 }

/* read the line once for each element, as if the others were not there */
 n = count_elements(text, text);
 mix = (leed_mix_t *)leed_need(malloc((size_t)n * sizeof(leed_mix_t)));
 for(next = text, k = 0; k < n; k ++, next ++)
 {
   next = read_element(next, &element);
   (void)write_element_line(text, n, k, line, sizeof(line));
   read_line(line, nsym, atom, temp, phaseinp, dr);
   mix[k].part = (real)element.part;
   mix[k].set = is_vacancy(&element) ? -1 : leed_leed_inp_phase_nd(phaseinp, dr, atom->t_type, p_phs_shifts);
 }
 (void)snprintf(phaseinp, sizeof(phaseinp), "%.*s", (int)strcspn(text, " \t\r\n"), text);
 atom->type = leed_inp_mixed(phaseinp, mix, n, atom->t_type, p_phs_shifts);
} /* end of function leed_inp_atom */

/********************************************************************/

/* The line of an atom of one element: position, name of the phase shifts, and vibrations (vaux[0 ... 3]) */
static void read_line(const char *text, int nsym, leed_atom_t *atom, real *temp, char *phaseinp, real *vaux)
{
char whatnext[STRSZ] = "";
int i, iaux;

 for(i=0; i<=3; i++) vaux[i] = 0.;

#ifdef REAL_IS_DOUBLE
 iaux = sscanf(text, " %255s %lf %lf %lf %255s %lf %lf %lf",
#endif
#ifdef REAL_IS_FLOAT
 iaux = sscanf(text, " %255s %f %f %f %255s %f %f %f",
#endif
               phaseinp, atom->pos+1, atom->pos+2, atom->pos+3, whatnext, vaux+1, vaux+2, vaux+3);

 atom->t_type = T_DIAG;
 for(i=1; i<=3; i++) atom->pos[i] /= BOHR;

/**********************************
  Displacements due to thermal vibrations:

  Eventually, the vector vaux will contain

    vaux[0] = <dr^2> = <dx^2> + <dy^2> + <dz^2>;
    vaux[1] = sqrt(<dx^2>),
    vaux[2] = sqrt(<dy^2>),
    vaux[3] = sqrt(<dz^2>),

  In the case of isotropic vibrations

    sqrt(<dx^2>) = sqrt(<dy^2>) = sqrt(<dz^2>) = sqrt(<dr^2>/3)
**********************************/

 if (iaux <= 5) for(i=0; i<=3; i++) vaux[i] = 0.;

 /* input of the isotropic root mean square displacement */
 else if( !strncmp(whatnext, "dr1", 3) )
 {
   vaux[0] = vaux[1]/BOHR;
   vaux[1] = vaux[2] = vaux[3] = vaux[0]/SQRT3;
   vaux[0] *= vaux[0];
 }

 /* input of root mean square displacements for each direction */
 else if( (!strncmp(whatnext, "dr3", 3) || (nsym && !strncmp(whatnext, "nd3", 3))) && (iaux >= 8) )
 {
   if( *whatnext == 'n' ) atom->t_type = T_NOND;

   for(i=1; i<=3; i++) vaux[i] /= BOHR;
   vaux[0] = SQUARE(vaux[1]) + SQUARE(vaux[2]) + SQUARE(vaux[3]);
 }

 /*
    Input of Debye temperature, atomic mass and temperature:
      vaux[1] = Debye temperature
      vaux[2] = atomic mass
      vaux[3] = temperature (has to be specified only for the first atom;
                if not specified, DEF_TEMP K is used)

      <r^2> is calculated in leed_inp_debye_temp
 */
 else if( !strncmp(whatnext, "dmt", 3) && (iaux >= 7) )
 {
   if(iaux >= 8) *temp = vaux[3];

   /* a vacancy of a mixed site has neither a Debye temperature nor a mass */
   vaux[0] = strcmp(phaseinp, "vacancy") ? leed_inp_debye_temp(vaux[1] , vaux[2] , *temp ) : 0.;
   vaux[1] = vaux[2] = vaux[3] = R_sqrt(vaux[0])/SQRT3;
 }

 /* different displacements in each direction are not possible with symmetry */
 else if( !nsym && !strncmp(whatnext, "nd3", 3) )
 {
#ifdef ERROR
   fprintf(STDERR, "*** error (leed_inp_atom): nd3 is only possible with cleed_nsym: %.*s\n",
           (int)strcspn(text, "\r\n"), text);
#endif
   exit(1);
 }
 else
 {
#ifdef WARNING
   fprintf(STDWAR, "* warning (leed_inp_atom): Could not interpret input: ");
   fprintf(STDWAR,"%s", whatnext);
   for(i=1; i<=iaux-5; i++) fprintf(STDWAR," %.3f", vaux[i]);
   fprintf(STDWAR,"\n");
#endif
   for(i=0; i<=3; i++) vaux[i] = 0.;
 }
} /* end of function read_line */
