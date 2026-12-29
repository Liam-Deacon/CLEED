/*********************************************************************
GH/27.09.00
  file contains functions:

  main (27.07.95)
     Main program for symmetrised LEED calculations

Changes:
 GH/27.07.95 - Creation
 GH/20.11.95 - set exit status explicitly to 0 upon correct termination.
 GH/03.09.97 - start to include symmetrisation (ROTATION).
 WB/24.03.98 - include function select_rot.
 WB/26.03.98 - prototype of function select_sym
                    search for rotation symmetry
                    set registry shifts
 WB/02.06.98 - new argument rot in leed_output_int (look row 696)
 WB/01.09.98 - mirrorsym

version 1.1
 GH/27.09.00 - version 1.1
 LD/21.04.14 - added --help and --version arguments
*********************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "gh_stddef.h"
#include "leed.h"
#include "leed_args.h"
#include "leed_def.h"
#include "leed_ver_sym.h" /* defines LEED_VERSION and LEED_NAME */
#include "proghelp.h"
#include "leed_energies.h"
#include "read_number.h"

#define FLAG_NONE  0
#define FLAG_READ  1
#define FLAG_WRITE 2

/*======================================================================*/

static void cleed_sym_energies(leed_energies_t *);

int cleed_sym_main(int argc, char *argv[])

/*********************************************************************
 Perform a LEED calculation for a general case
 
 INPUT:

 DESIGN:
 
*********************************************************************/
{
leed_cryst_t *bulk;
leed_cryst_t *over;
leed_phs_t *phs_shifts;
leed_beam_t *beams_all;
leed_beam_t *beams_out;
leed_var_t *v_par;
leed_energy_t *eng;


int ctr_flag;  /****i wegen control****/
int early_return;
int i_arg;
int n_set;

int n_eng, n_threads;
leed_energies_t run;

char linebuffer[STRSZ];

char bul_file[STRSZ];                 /* input/output files */
char par_file[STRSZ];
char pro_name[STRSZ];
char res_file[STRSZ];
char part[STRSZ];                     /* value of the option -p */

FILE *pro_stream;
FILE *res_stream;
 
 res_stream = pro_stream = NULL;

/* a wrong value is an error before the output file is opened */
 n_threads = leed_energies_threads();


 bulk = over = NULL;
 phs_shifts = NULL;
 beams_all = NULL;
 beams_out = NULL;
 v_par = NULL;
 eng = NULL;
 
 n_set = 0;

/*********************************************************************
  Preset parameters set by arguments
*********************************************************************/

  strncpy(bul_file,"---", STRSZ);

  strncpy(par_file,"---", STRSZ);
  strncpy(res_file,"leed.res", STRSZ);
  strncpy(pro_name,"leed.pro", STRSZ);

  ctr_flag = FLAG_NONE;
  run.part = 0;
  run.n_parts = 0;
  early_return = 0;

/*********************************************************************
  Decode arguments:

    -b <bul_file> - (optional input file) bulk and non-geometrical 
                    parameters.
    -i <par_file> - (mandatory input file) overlayer parameters of all 
                    parameters (if bul_file does not exist).
    -o <res_file> - (output file) IV output.
    -r <pro_name> - (input file) read the bulk reflection matrices saved
                    with -w. All other parameters must be given as usual.
    -w <pro_name> - (output file) save the bulk reflection matrices.
    -e            - only read the input files, no calculation.
    -p <k>/<n>    - calculate only every n-th energy, starting with number k.
                    Not together with -r or -w.
*********************************************************************/

 for (i_arg = 1; i_arg < argc; i_arg++)
 {
  if(*argv[i_arg] != '-')
  {
#ifdef ERROR
   fprintf(STDERR,"*** error (%s):\tsyntax error:\n", LEED_NAME);
   fprintf(STDERR,"\tusage: \tcleed_sym -i <par_file> -o <res_file>");
   fprintf(STDERR," [-b <bul_file> -r <pro_name> -w <pro_name> -e -p <k>/<n> -h -V]\n");
#endif
   exit(1);
  }
  else
  {

/* Display help */
      if(strcmp(argv[i_arg], "-h") == 0 ||
         strcmp(argv[i_arg], "--help") == 0) 
      {
        usage_sym(stdout);
        exit(0);
      }  

/* Display program information */
      if(strcmp(argv[i_arg], "-V") == 0 || 
         strcmp(argv[i_arg], "--version") == 0)
      {
        info_sym(); 
        exit(0);
      }
      
/* Read parameter input file */
   if(strcmp(argv[i_arg], "-b") == 0)
   {
    leed_arg_value(bul_file, STRSZ, argc, argv, &i_arg, LEED_NAME);
   }

/* Read parameter input file */
   else if(strcmp(argv[i_arg], "-i") == 0)
   {
    leed_arg_value(par_file, STRSZ, argc, argv, &i_arg, LEED_NAME);
   }

/* Read name of the results file */
   else if(strcmp(argv[i_arg], "-o") == 0)
   {
    leed_arg_value(res_file, STRSZ, argc, argv, &i_arg, LEED_NAME);
   }

/* The matrices are either read or written */
   else if( (ctr_flag != FLAG_NONE) &&
            ((strcmp(argv[i_arg], "-r") == 0) || (strcmp(argv[i_arg], "-w") == 0)) )
   {
#ifdef ERROR
    fprintf(STDERR,
    "*** error (%s): only one option -r or -w is possible\n", LEED_NAME);
#endif
    exit(1);
   }

/* Read project name for reading matrices */
   else if(strcmp(argv[i_arg], "-r") == 0)
   {
    ctr_flag = FLAG_READ;
    leed_arg_value(pro_name, STRSZ, argc, argv, &i_arg, LEED_NAME);
   }

/* Read project name for writing matrices */
   else if(strcmp(argv[i_arg], "-w") == 0)
   {
    ctr_flag = FLAG_WRITE;
    leed_arg_value(pro_name, STRSZ, argc, argv, &i_arg, LEED_NAME);
   }

/* Only read the input files */
   else if(strcmp(argv[i_arg], "-e") == 0)
   {
    early_return = 1;
   }

/* Calculate only a part of the energies */
   else if(strcmp(argv[i_arg], "-p") == 0)
   {
    leed_arg_value(part, STRSZ, argc, argv, &i_arg, LEED_NAME);
    leed_energies_part(part, &run.part, &run.n_parts);
   }

   else
   {
#ifdef ERROR
    fprintf(STDERR,
    "*** error (%s): unknown option \"%s\", see cleed_sym -h\n",
    LEED_NAME, argv[i_arg]);
#endif
    exit(1);
   }
  } /* else */
 }  /* for i_arg */

/************************** 
   Write cpu time to output
***************************/
  sprintf(linebuffer,"(%s): start program", LEED_NAME);
  leed_cpu_time(STDCPU,linebuffer);

/*********************************************************************
  Check arguments:
  - check existence of par_file.
  - if bul_file is not specified, use par_file instead.
  - an output file must not be another file of this calculation.
  - open the files: an old file is only overwritten if all arguments are right.
*********************************************************************/

 if(strncmp(par_file, "---", 3) == 0)
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (%s): no parameter input file (option -i) specified\n", LEED_NAME);
#endif
   exit(1);
 }

 if(strncmp(bul_file, "---", 3) == 0)
 {
   strncpy(bul_file, par_file, STRSZ);
 }

 if(early_return && (ctr_flag == FLAG_WRITE))
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (%s): there are no matrices for -w with the option -e\n", LEED_NAME);
#endif
   exit(1);
 }

 if( (run.n_parts > 0) && (ctr_flag != FLAG_NONE) )
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (%s): the option -p is not possible with -r or -w\n", LEED_NAME);
#endif
   exit(1);
 }

 leed_arg_output(res_file, "-o", par_file, bul_file, LEED_NAME);
 if(ctr_flag == FLAG_WRITE)
   leed_arg_output(pro_name, "-w", par_file, bul_file, LEED_NAME);
 if(ctr_flag != FLAG_NONE)
   leed_arg_output(res_file, "-o", pro_name, pro_name, LEED_NAME);

 if( (ctr_flag == FLAG_READ) && ((pro_stream = fopen(pro_name,"rb")) == NULL) )
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (%s): could not open project file \"%s\" for reading\n",
   LEED_NAME, pro_name);
#endif
   exit(1);
 }

 if(strncmp(res_file, "leed.res", 8) == 0)
 {
#ifdef WARNING
   fprintf(STDWAR,
           "* warning (%s): no output file (option -o) specified\n", LEED_NAME);
   fprintf(STDWAR,"\toutput will be written to file \"%s\"\n", res_file);
#endif
 }

 if ((res_stream = fopen(res_file,"w")) == NULL)
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (%s): could not open output file \"%s\"\n",
   LEED_NAME, res_file);
#endif
   exit(1);
 }

/*********************************************************************
  Read input parameters
*********************************************************************/

 check_input_files(bul_file, par_file, STRSZ);
 leed_inp_read_bul_sym(&bulk, &phs_shifts, bul_file);
 leed_inp_leed_read_par(&v_par, &eng, bulk, bul_file);
 if(R_fabs(R_sin(v_par->theta)) > 1.e-6)
 {
/* The beams are only equivalent at normal incidence. */
#ifdef ERROR
   fprintf(STDERR,
   "*** error (CLEED_SYM): only for normal incidence (it: 0.), use cleed_nsym\n");
#endif
   exit(1);
 }
 leed_read_overlayer_sym(&over, &phs_shifts, bulk, par_file);
 n_set = leed_beam_gen_sym(&beams_all, bulk, over, v_par, leed_energy_last(eng));
   
/**** leed_inp_show_beam_op(bulk, over, phs_shifts);***/
 if(early_return)
 {
   fprintf(STDCTR, "(%s): EARLY RETURN \n", LEED_NAME);
   exit(0);
 }

 leed_out_head_2 (LEED_VERSION, LEED_NAME, res_stream);
 leed_out_vr(res_stream, &v_par->vr_energy);
 leed_output_beam_list (&beams_out, beams_all, eng, v_par, res_stream);

#ifdef CONTROL
 fprintf(STDCTR, "(%s): E_ini = %.1f, E_fin = %.1f, E_stp %.1f\n", 
         LEED_NAME, eng->ini*HART, eng->fin*HART, eng->stp*HART);
#endif

/*********************************************************************
 Energy Loop
*********************************************************************/

 if(over->nlayers < 1)
 {
#ifdef ERROR
   fprintf(STDERR, "*** error (%s): no overlayer atoms in input\n", LEED_NAME);
#endif
   exit(1);
 }

 n_eng = leed_energy_count(eng);
 if(n_eng < 1)
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (%s): no energies between ei = %.1f and ef = %.1f with es = %.1f\n",
   LEED_NAME, eng->ini*HART, eng->fin*HART, eng->stp*HART);
#endif
   exit(1);
 }

/* All input is right: now an old file with matrices can be overwritten */
 if( (ctr_flag == FLAG_WRITE) && ((pro_stream = fopen(pro_name,"wb")) == NULL) )
 {
#ifdef ERROR
   fprintf(STDERR,
   "*** error (%s): could not open project file \"%s\" for writing\n",
   LEED_NAME, pro_name);
#endif
   exit(1);
 }

/* The threads share this table and do not change it: 2*l_max is the highest
   value which they need. */
  mk_cg_coef(2*v_par->l_max);

/* bulk matrices are read or written in the order of the energies */
  run.bulk = bulk;
  run.over = over;
  run.phs_shifts = phs_shifts;
  run.beams_all = beams_all;
  run.beams_out = beams_out;
  run.v_par = v_par;
  run.n_set = n_set;
  run.ctr_flag = ctr_flag;
  run.pro_stream = pro_stream;
  leed_energies_run(&run, cleed_sym_energies, eng, n_eng, res_stream,
                    (ctr_flag == FLAG_NONE) ? n_threads : 1);

/*****************************************************************************************/


#ifdef CONTROL_IO
 fprintf(STDCTR, "(%s): end of energy loop: close files\n", LEED_NAME);
#endif
 if( (ctr_flag == FLAG_WRITE) || (ctr_flag == FLAG_READ) ) 
   fclose(pro_stream);

 if(fclose(res_stream) != 0)
 {
#ifdef ERROR
   fprintf(STDERR, "*** error (LEED): could not write the results\n");
#endif
   exit(1);
 }

#ifdef CONTROL
 fprintf(STDCTR, "\n\n(%s):\tCORRECT TERMINATION", LEED_NAME);
#endif

/* Write cpu time to output */ 
 leed_cpu_time(STDCPU,"");

/* set exit status explicitly */
 exit(0);

} /* end of cleed_sym_main */

/*======================================================================*/

static void cleed_sym_energies(leed_energies_t *run)

/*********************************************************************
 Energy loop. May run in several threads at the same time, therefore
 everything which is changed here belongs to this thread.
*********************************************************************/
{
leed_cryst_t *bulk = run->bulk;
leed_cryst_t *over = run->over;
leed_phs_t *phs_shifts = run->phs_shifts;
leed_beam_t *beams_all = run->beams_all;
leed_beam_t *beams_out = run->beams_out;
leed_beam_t *beams_now = NULL;
leed_beam_t *beams_set = NULL;
leed_var_t par = *run->v_par;
leed_var_t *v_par = &par;

mat Tpp,   Tmm,   Rpm,   Rmp;
mat Tpp_s, Tmm_s, Rpm_s, Rmp_s;
mat R_bulk, R_tot;
mat Amp;

int i_c;
int n_beams_now, n_beams_set;
int i_set, n_set = run->n_set, offset;
int i_layer;
int ctr_flag = run->ctr_flag;

real energy;
real vec[4];

char linebuffer[STRSZ];
FILE *pro_stream = run->pro_stream;
FILE *res_stream;

  Tpp   =  Tmm   =  Rpm   =  Rmp   = NULL;
  Tpp_s =  Tmm_s =  Rpm_s =  Rmp_s = NULL;
  R_bulk = R_tot = NULL;
  Amp = NULL;
  par.p_tl = NULL;

  mk_ylm_coef(2*v_par->l_max);

  while( leed_energies_next(run, &energy) )
  {
    leed_par_update(v_par, phs_shifts, energy);
    n_beams_now = leed_beam_get_selection(&beams_now, beams_all, v_par, bulk->dmin);

#ifdef CONTROL
      fprintf(STDCTR, "(%s):\n\t => E = %.1f eV (%d beams used) <=\n\n",
              LEED_NAME, v_par->eng_v*HART, n_beams_now);
#endif
  

/*********************************************************************
  BULK:
  Loop over beam sets
*********************************************************************/

    if( ctr_flag == FLAG_READ )
    {

/****   Read matrix R_bulk. *****/

      R_bulk = leed_bulk_read(R_bulk, pro_stream, bulk, v_par, beams_now);
      if(R_bulk == NULL) exit(1);
#ifdef CONTROL_IO
      fprintf(STDCTR, "(%s): Read bulk matrix from file\n", LEED_NAME);
      matshowpar(R_bulk);
#endif
    }
    else        /* (FLAG_NONE, FLAG_WRITE) */
    {
/************************************************************
 
   Create matrix R_bulk that will eventually contain the bulk 
   reflection matrix 

***************************************************************/

      R_bulk = matalloc(R_bulk, n_beams_now, n_beams_now, NUM_COMPLEX);
      for(offset = 1, i_set = 0; i_set < n_set; i_set ++)
      {
        n_beams_set = leed_beam_set(&beams_set, beams_now, i_set);

/*********************************************************************
    Loop over periodic bulk layers
*********************************************************************/

  /********************************************************* 
    Calculate scattering matrices for bottom-most bulk layer:
     - single Bravais layer or composite layer
  **********************************************************/
#ifdef CONTROL_FLOW
        fprintf(STDCTR, "(%s periodic): bulk layer %d/%d, set %d/%d\n", 
                LEED_NAME, 0, bulk->nlayers - 1, i_set, n_set - 1);
#endif
        if( (bulk->layers + 0)->natoms == 1)
        {
          leed_ms_sym( &Tpp, &Rpm, 
                    v_par, (bulk->layers + 0), beams_set);
          Tmm = matcop(Tmm, Tpp);
          Rmp = matcop(Rmp, Rpm);
        }
        else
        {
          leed_ms_compl_sym( &Tpp, &Tmm, &Rpm, &Rmp,
                    v_par, (bulk->layers + 0), beams_set);
        }
  
     /* calculate scattering matrices for bottom-most bulk layer */
        for(i_layer = 1; 
            ( (bulk->layers+i_layer)->periodic == 1) && 
            (i_layer < bulk->nlayers); 
            i_layer ++)
        {
#ifdef CONTROL_FLOW
        fprintf(STDCTR, "(%s periodic): bulk layer %d/%d, set %d/%d\n", 
                LEED_NAME, i_layer, bulk->nlayers - 1, i_set, n_set - 1);
#endif

    /*************************************************************** 
      Calculate scattering matrices R/T_s for a single bulk layer 
       - single Bravais layer or composite layer
    ****************************************************************/
          if( (bulk->layers + i_layer)->natoms == 1)
          {
            leed_ms_sym( &Tpp_s, &Rpm_s, 
                      v_par, (bulk->layers + i_layer), beams_set);
            Tmm_s = matcop(Tmm_s, Tpp_s);
            Rmp_s = matcop(Rmp_s, Rpm_s);
          }
          else
          {
            leed_ms_compl_sym( &Tpp_s, &Tmm_s, &Rpm_s, &Rmp_s,
                      v_par, (bulk->layers + i_layer), beams_set);
          }

    /**************************************************************** 
       Add the single layer matrices to the rest by layer doubling 
       - inter layer vector is the vector between layers
         (i_layer - 1) and (i_layer): 
         (bulk->layers + i_layer)->vec_from_last
    *****************************************************************/ 

          leed_ld_2lay( &Tpp,  &Tmm,  &Rpm,  &Rmp,
                   Tpp,   Tmm,   Rpm,   Rmp,
                   Tpp_s, Tmm_s, Rpm_s, Rmp_s,
                   beams_set, (bulk->layers + i_layer)->vec_from_last);


       } /* for i_layer (bulk) */

   /******************************************************************* 
      Layer doubling for all periodic bulk layers until convergence is 
      reached:
       - inter layer vector is (bulk->layers + 0)->vec_from_last
   ********************************************************************/

        Rpm = leed_ld_2n( Rpm, Tpp, Tmm, Rpm, Rmp, 
                     beams_set, (bulk->layers + 0)->vec_from_last);

   /*******************************************************************
     Calculate scattering matrices for top-most bulk layer if it is
     not periodic
      - single Bravais layer or composite layer
   ********************************************************************/
        if( i_layer == bulk->nlayers - 1 )
        {
#ifdef CONTROL_FLOW
        fprintf(STDCTR, "(%s): bulk layer %d/%d, set %d/%d\n", 
                LEED_NAME, i_layer, bulk->nlayers - 1, i_set, n_set - 1);
#endif
          if( (bulk->layers + i_layer)->natoms == 1)
          {
            leed_ms_sym( &Tpp_s, &Rpm_s,
                      v_par, (bulk->layers + i_layer), beams_set);
            Tmm_s = matcop(Tmm_s, Tpp_s);
            Rmp_s = matcop(Rmp_s, Rpm_s);
          }
          else
          {
            leed_ms_compl_sym( &Tpp_s, &Tmm_s, &Rpm_s, &Rmp_s,
                      v_par, (bulk->layers + i_layer), beams_set);
          }
    /********************************************************************
       Add the single layer matrices of the top-most layer to the rest 
       by layer doubling:
       - inter layer vector is the vector between layers
         (i_layer - 1) and (i_layer): 
         (bulk->layers + i_layer)->vec_from_last
    ********************************************************************/
          Rpm = leed_ld_2lay_rpm(Rpm, Rpm, Tpp_s, Tmm_s, Rpm_s, Rmp_s,
                          beams_set, (bulk->layers + i_layer)->vec_from_last);
        }  /* if( i_layer == bulk->nlayers - 1 ) */

   /********************************************************
     Insert reflection matrix for this beam set into R_bulk.
   *********************************************************/
        R_bulk = matins(R_bulk, Rpm, offset, offset);
        offset += n_beams_set;

   /**************************
     Write cpu time to output
   ****************************/
        sprintf(linebuffer,"(%s): bulk layers set %d, E = %.1f", 
                LEED_NAME, i_set, energy*HART);
        leed_cpu_time(STDCPU,linebuffer);
      }  /* for i_set */
      
      if( ctr_flag == FLAG_WRITE) 
      {
        if(leed_bulk_write(pro_stream, R_bulk, bulk, v_par, beams_now) != 1) exit(1);
#ifdef CONTROL_IO
        fprintf(STDCTR, "(%s): Write bulk matrix to file\n", LEED_NAME);
#endif
      }

    } /* else (FLAG_NONE, FLAG_WRITE) */


#ifdef CONTROL_MAT
        fprintf(STDCTR, "(%s): Bulk matrix:\n", LEED_NAME);
        matshowabs(R_bulk);
        matshow(R_bulk);
#endif

/*****************************************************************
  OVERLAYER
  Loop over all overlayer layers
*********************************************************************/

    for(i_layer = 0; i_layer < over->nlayers; i_layer ++)
    {
#ifdef CONTROL_FLOW
      fprintf(STDCTR, "(%s): overlayer %d/%d\n", 
              LEED_NAME, i_layer, over->nlayers - 1);
#endif
  /***********************************************************
     Calculate scattering matrices for a single overlayer layer
      - single Bravais layer or composite layer
   ************************************************************/
      if( (over->layers + i_layer)->natoms == 1)
      {
        leed_ms_sym( &Tpp_s, &Rpm_s,
                  v_par, (over->layers + i_layer), beams_now);
        Tmm_s = matcop(Tmm_s, Tpp_s);
        Rmp_s = matcop(Rmp_s, Rpm_s);
      }
      else
      {
        leed_ms_compl_sym( &Tpp_s, &Tmm_s, &Rpm_s, &Rmp_s,
                  v_par, (over->layers + i_layer), beams_now);
      }

  /**********************************************************************
     Add the single layer matrices to the rest by layer doubling:
     - if the current layer is the bottom-most (i_layer == 0),
       the inter layer vector is calculated from the vectors between
       top-most bulk layer and origin 
       ( (bulk->layers + nlayers)->vec_to_next )
       and origin and bottom-most overlayer
       (over->layers + 0)->vec_from_last.

     - inter layer vector is the vector between layers
       (i_layer - 1) and (i_layer): (over->layers + i_layer)->vec_from_last
  *************************************************************************/
      if (i_layer == 0)
      {
        for(i_c = 1; i_c <= 3; i_c ++)
        {
          vec[i_c] = (bulk->layers + bulk->nlayers - 1)->vec_to_next[i_c]
                     + (over->layers + 0)->vec_from_last[i_c];
        }

        R_tot = leed_ld_2lay_rpm(R_tot, R_bulk, Tpp_s, Tmm_s, Rpm_s, Rmp_s,
                          beams_now, vec);
      }
      else
      {
        R_tot = leed_ld_2lay_rpm(R_tot, R_tot, Tpp_s, Tmm_s, Rpm_s, Rmp_s,
                          beams_now, (over->layers + i_layer)->vec_from_last);
      }

   /**************************
     Write cpu time to output
   ***************************/
      sprintf(linebuffer,"(%s): overlayer %d, E = %.1f", 
              LEED_NAME, i_layer, energy * HART);
      leed_cpu_time(STDCPU,linebuffer);

    }  /* for i_layer (overlayer) */

/*********************************************
   Add propagation towards the potential step.
**********************************************/
    vec[1] = vec[2] = 0.;
    vec[3] = 1.25 / BOHR;

/**** No scattering at pot. step ****/
    Amp = leed_ld_potstep0(Amp, R_tot, beams_now, v_par->eng_v, vec);
    res_stream = leed_energies_begin_output(run);
    leed_output_iint_sym(Amp, beams_now, beams_out, v_par, res_stream);
    leed_energies_end_output(run);

/**Write cpu time to output**/
   sprintf(linebuffer,"  %.1f   %d  ",energy * HART,n_beams_now);
    leed_cpu_time(STDERR,linebuffer);


  } /* end of energy loop */
} /* end of cleed_sym_energies */

#ifndef CLEED_NO_MAIN
int main(int argc, char *argv[])
{
  return cleed_sym_main(argc, argv);
}
#endif
