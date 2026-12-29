/*********************************************************************
GH/29.08.95
  CRFAC

  Program calculates different R factors.
*********************************************************************/
#include <math.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "crfac.h"
#include "gh_stddef.h"

/*********************************************************************/

static void no_memory_left(void)
{
 fprintf(STDERR, "*** error (crfac): not enough memory\n");
 exit(1);
}

/*
 One line for each group of IV curves with the same ID (id= in the control file), in the
 sequence of the control file. The shift is that of the best average R factor.
*/
static void write_groups(FILE *output, const struct crivcur *iv_cur, const struct crargs *args,
                         real shift, const char *name)
{
 struct crargs one_shift = *args;
 struct crivcur *group;
 int n_list, n_group, i, j;

 one_shift.s_ini = one_shift.s_fin = shift;
 one_shift.count_lost = 0;                            /* only for the average of all */
 for(n_list = 0; iv_cur[n_list].group_id != I_END_OF_LIST; n_list ++) { ; }
 group = (struct crivcur *)malloc((n_list + 1) * sizeof(struct crivcur));
 if(group == NULL) no_memory_left();

 for(i = 0; i < n_list; i ++)
 {
   const int id = iv_cur[i].group_id;
   real r_group, s_group, e_range;
   int n_used;

   for(j = 0; iv_cur[j].group_id != id; j ++) { ; }
   if(j < i) continue;                       /* this group is already done */
   for(n_group = 0; j < n_list; j ++)
     if(iv_cur[j].group_id == id) group[n_group ++] = iv_cur[j];
   group[n_group].group_id = I_END_OF_LIST;

   n_used = cr_best_shift(group, &one_shift, NULL, &r_group, &s_group, &e_range);
   if(n_used < 0) no_memory_left();
   if(n_used == 0)
     fprintf(STDWAR, "* warning (crfac): no curves to compare in the group id=%d for shift %.2f eV\n", id, shift);
   else
     fprintf(output, "%.6f %.6f %.2f %.2f\t\t#  %s of the group id=%d\n",
             r_group, R_sqrt(args->vi * 8. / e_range), s_group, e_range, name, id);
 }
 free(group);
}

/*********************************************************************/

int main(int argc, char *argv[])

/**********************************************************************
  Program calculates different R factors.
**********************************************************************/

{

int i_list;

real r_min, s_min, e_range;
real rr;
real lost = 0.;                   /* part of r_min which comes from beams that do not exist in the theory */

/*
 main structures:
*/
struct crargs  args;              /* program parameters from argument list */
	struct crivcur *iv_cur;           /* input data */
	
	char rfversion[STRSZ];            /* current program version */
	const char *r_name = "Rp";        /* type of the R factor */
	FILE *output = STDOUT;

/* print program version */
 rf_version(rfversion);
#ifdef CONTROL
 fprintf(STDCTR,"\n\t%s\n\n", rfversion);
#endif

/**********************************************************************
  Read arguments and set up program parameters (args)
**********************************************************************/
 args = cr_rdargs(argc, argv);

/**********************************************************************
  Read data from files 
**********************************************************************/
 if (args.outfile != NULL && (!strcmp(args.outfile, "-") || !strcmp(args.outfile, "stdout"))) args.outfile = NULL;
 iv_cur = cr_input(args.ctrfile, args.thefile, args.outfile, args.iv_file, args.count_lost);

#ifdef CONTROL
 fprintf(STDCTR,"crfac: after cr_input\n");
#endif

/**********************************************************************
  Smooth (and sort) IV curves
  Prepare cubic spline
**********************************************************************/

 if (args.vi / 2. < ENG_TOLERANCE)
   fprintf(STDWAR, "* warning (crfac): the potential of the option -v is below %.1f eV, the curves are not smoothed\n",
           2. * ENG_TOLERANCE);

 for(i_list = 0; iv_cur[i_list].group_id != I_END_OF_LIST; i_list ++)
 {
   const int ok = cr_prepare(iv_cur+i_list, args.vi, STDWAR);

   if (ok == I_NO_MEMORY) no_memory_left();
   if (ok == 0)
   {
     fprintf(STDWAR, "* warning (crfac): IV curve No. %d is not used: less than two measured intensities are left\n", i_list);
     iv_cur[i_list].weight = 0.;
   }
 }  /* for i_list */
 
#ifdef CONTROL
 fprintf(STDCTR,"before cr_rmin\n");
#endif
 
 r_min = cr_rmin(iv_cur, &args, &r_min, &s_min, &e_range);
 rr = R_sqrt(args.vi * 8. / e_range);

#ifdef CONTROL
 if(args.r_type == RP_FACTOR)       fprintf(STDCTR,"Rp = ");
 else if (args.r_type == RS_FACTOR) fprintf(STDCTR,"Rs = ");
 else if (args.r_type == R1_FACTOR) fprintf(STDCTR,"R1 = ");
 else if (args.r_type == R2_FACTOR) fprintf(STDCTR,"R2 = ");
 else if (args.r_type == RB_FACTOR) fprintf(STDCTR,"Rb1 = ");
 fprintf(STDCTR, "%.6f, RR = %.6f (shift = %4.1f, eng. overlap = %.1f)\n", 
 r_min, rr, s_min, e_range);
#endif

/**********************************************************************
  Write the R factors to the standard output or to a file
**********************************************************************/
 if (args.outfile != NULL)
 {
   output = fopen(args.outfile, "w");
   if (output == NULL)
   {
     fprintf(STDERR, "*** error (crfac): could not open the output file \"%s\"\n", args.outfile);
     exit(1);
   }
 }

 if (args.r_type == RS_FACTOR)      r_name = "Rs";
 else if (args.r_type == R1_FACTOR) r_name = "R1";
 else if (args.r_type == R2_FACTOR) r_name = "R2";
 else if (args.r_type == RB_FACTOR) r_name = "Rb1";
 fprintf(output, "%.6f %.6f %.2f %.2f\t\t#  %-3s RR  shift  range", r_min, rr, s_min, e_range, r_name);
 if (args.count_lost) lost = cr_lost_beams(iv_cur, args.vi, NULL);
 if (lost > 0.) fprintf(output, ", with lost beams: %.6f", lost);   /* csearch reads this number */
 fprintf(output, "\n");
 if (args.all_groups) write_groups(output, iv_cur, &args, s_min, r_name);

 if (fflush(output) != 0 || ferror(output) || (args.outfile != NULL && fclose(output) != 0))
 {
   fprintf(STDERR, "*** error (crfac): could not write the R factors\n");
   exit(1);
 }
 return 0;
}      /* end of main */
