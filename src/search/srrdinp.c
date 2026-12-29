/***********************************************************************
 GH/02.04.03

 file contains function:

  int sr_rdinp(char * inp_file)

 Read input atom positions and convert them to parameter strings.

 Changes:

GH/21.08.95 - Creation
GH/27.09.95 - Change switch/case into if - else if chains,
              Read R factor parameters
GH/28.09.95 - Read a1/2, b1/2, m1/2 either from inp_file or from 
              <sr_project>.bul.
GH/29.12.95 - read reference list directly without specifying any symmetry.
WB/29.09.98 - change BUFSZ and some CONTROLS ...
              find a fault: buf size STRSZ ... 
              set for allocation sr_atoms : n_atoms+2 
GH/29.09.00 - calculate dr2 for dmt input in function leed_inp_debye_temp
GH/31.03.03 - Added theta_0 and phi_0 for the angle search, use i_par_theta/phi

***********************************************************************/

#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <strings.h>
#include <string.h>
#include <stdlib.h>

#include "cleed_memory.h"
#include "search.h"
#include "read_number.h"

#ifdef ERROR
#ifdef EXIT_ON_ERROR
#define ALLERR(x) \
        fprintf(STDERR," *** error (sr_rdinp): allocation error (%s)\n",x); \
        exit(1)
#else
#define ALLERR(x) \
        fprintf(STDERR," *** error (sr_rdinp): allocation error (%s)\n",x); \
        return(-1)
#endif
#else      /* ifdef ERROR */
#ifdef EXIT_ON_ERROR
#define ALLERR(x) exit(1)
#else
#define ALLERR(x) return(-1)
#endif
#endif


#ifndef GEO_TOLERANCE
#define GEO_TOLERANCE 0.0001
#endif

#ifndef PREF_DEBWAL
#define PREF_DEBWAL 1559.04170632481439  /* prefactor for the evaluation
                                            of <dr^2> from temperature
                                            and Debye temperature: 9/(m*k_B) */
#endif

#define DEF_TEMP 300.                    /* default temperature */
#define BUFSZ    1024                    /* max. length of input line */
#define MAX_PAR  1000                    /* max. number of parameters (spn) */
#define MAX_PHI  3600.                   /* max. angle ip in degrees, in both directions */
#define SAME_LATTICE 0.01                /* rel. difference of lattice vectors with two or more decimals */
#ifndef STRSZ
#define STRSZ  256
#endif

/**********************************************************************/

extern struct sratom_str *sr_atoms;
extern struct search_str *sr_search;
extern char *sr_project;

/* Stop the program because of a wrong line of the input file */
static void sr_rdinp_stop(const char *message, const char *line)
{
 fprintf(STDERR, "*** error (sr_rdinp): %s: %.*s\n", message, (int)strcspn(line, "\r\n"), line);
 exit(1);
}

/* Read the integer number at *text, which moves behind it. Returns 1, or 0 if there is no complete number. */
static int sr_rdinp_int(const char **text, int *value)
{
 char *end;
 const long number = strtol(*text, &end, 10);

 if( (end == *text) || (strchr(" \t\r\n#", *end) == NULL) || (labs(number) > 1000000) ) return(0);
 *value = (int)number;
 *text = end;
 return(1);
}

/* Read a switch: 0, 1, or nothing for 1 */
static int sr_rdinp_switch(const char *text, const char *line)
{
 int value = 1;

 text += strspn(text, " \t\r\n");
 if( (*text != '\0') && (*text != '#') && (!sr_rdinp_int(&text, &value) || (value < 0) || (value > 1)) )
   sr_rdinp_stop("0 or 1 is expected", line);
 return(value);
}

/* The next word of the line must fit into a string with STRSZ characters. Returns its length. */
static size_t sr_rdinp_word(const char *text, const char *line)
{
 const size_t length = strcspn(text, " \t\r\n");

 if(length >= STRSZ) sr_rdinp_stop("a name with more than 255 characters", line);
 return(length);
}

/* Copy "nd3" and its three values from the line of an atom, without a change. text: the line from the name on.
   Does nothing if the line has another keyword. */
static void sr_rdinp_nd3(const char *text, const char *line, char *vibration)
{
 int begin = 0, end = 0;

 (void)sscanf(text, "%*s %*s %*s %*s %n%*s %*s %*s %*s%n", &begin, &end);
 if( (end == 0) || (strncmp(text+begin, "nd3", 3) != 0) ) return;
 if(end - begin >= STRSZ) sr_rdinp_stop("the values of nd3 have more than 255 characters", line);
 (void)snprintf(vibration, STRSZ, "%.*s", end - begin, text+begin);
}

/* Read the line of an atom of one element from its name on: position and vibrations. line: for the message */
static void sr_rdinp_atom(const char *text, const char *line, struct sratom_str *atom, real *temp)
{
 char whatnext[STRSZ];
 real vaux[4];
 int iaux;

/* 255 = STRSZ - 1 */
 #ifdef REAL_IS_DOUBLE
   iaux = sscanf(text," %255s %lf %lf %lf %255s %lf %lf %lf",
 #endif
 #ifdef REAL_IS_FLOAT
   iaux = sscanf(text," %255s %f %f %f %255s %f %f %f",
 #endif
        atom->name,
        &(atom->x),
        &(atom->y),
        &(atom->z),
        whatnext, 
        vaux+1, vaux+2, vaux+3);
 if( (iaux >= 5) && (strlen(whatnext) >= STRSZ - 1) )
   sr_rdinp_stop("a name with more than 255 characters", line);
  

 /**********************************
 Input of phaseshifts and displacements due to thermal vibrations:

 Eventually, the vector vaux will contain

   vaux[0] = <dr^2> = <dx^2> + <dy^2> + <dz^2>;
   vaux[1] = sqrt(<dx^2>),
   vaux[2] = sqrt(<dy^2>),
   vaux[3] = sqrt(<dz^2>),

 In the case of isotropic vibrations

   sqrt(<dx^2>) = sqrt(<dy^2>) = sqrt(<dz^2>) = sqrt(<dr^2>/3)
 **********************************/

 if ( (iaux <= 4) || (strchr("#!;", *whatnext) != NULL) )      /* no vibrations, or a comment */
   atom->dr = 0.;
 else
 {

   /* input of the isotropic root mean square displacement */
   if( ( !strncmp(whatnext, "dr1", 3) ) && (iaux >= 6) )
   {
     atom->dr = vaux[1];
   }


   /* input of root mean square displacements for each direction */
   else if( ( !strncmp(whatnext, "dr3", 3) ) && (iaux >= 8) )
   {
     atom->dr = 
       R_sqrt( SQUARE(vaux[1]) + SQUARE(vaux[2]) + SQUARE(vaux[3]) );
   }

   /*

  Input of Debye temperature, atomic mass and temperature:
    vaux[1] = Debye temperature
    vaux[2] = atomic mass
    vaux[3] = temperature (has to be specified only for the first atom;
              if not specified, 300 K is used)

    <r^2> (in atomic units ) is calculated in leed_inp_debye_temp
    
   */
   else if( ( !strncmp(whatnext, "dmt", 3) ) && (iaux >= 7) )
   {
     if(iaux >= 8) *temp = vaux[3];
     else if( IS_EQUAL_REAL(*temp, DEF_TEMP))
     {
       #ifdef WARNING
         fprintf(STDWAR, "* warning (sr_rdinp): "
                "temperature input is missing %.1f K used instead.\n",
                *temp);
       #endif
       ;
     }

     /* a vacancy of a mixed site has neither a Debye temperature nor a mass */
     vaux[0] = strcmp(atom->name, "vacancy") ? leed_inp_debye_temp(vaux[1], vaux[2], *temp) : 0.;
     atom->dr = R_sqrt(vaux[0]) * BOHR;
     
     #ifdef CONTROL
       fprintf(STDCTR, "(sr_rdinp): temp = %.1f dr = %.3f\n",
       *temp, atom->dr);
     #endif
   }
   /* different displacements in x, y and z: only the LEED program uses them, see sr_rdinp_nd3 */
   else if( ( !strncmp(whatnext, "nd3", 3) ) && (iaux >= 8) )
     atom->dr = 0.;

   else
     sr_rdinp_stop("the word behind the position must be dr1, dr3, nd3 or dmt, and a comment must begin with #", line);
 }
}

/* Lattice vectors of the superstructure: b = m*a */
static void super_lattice(real *b, const real *m, const real *a1, const real *a2)
{
 b[1] = m[1] * a1[1] + m[2] * a2[1];
 b[3] = m[1] * a1[2] + m[2] * a2[2];
 b[2] = m[3] * a1[1] + m[4] * a2[1];
 b[4] = m[3] * a1[2] + m[4] * a2[2];
}

/* Do both pairs of vectors make the same lattice, except for rounded numbers? The vectors themselves can be different. */
static int is_same_lattice(const real *b, const real *other)
{
 const real area = R_fabs(b[1]*b[4] - b[2]*b[3]), other_area = R_fabs(other[1]*other[4] - other[2]*other[3]);
 real b_short[5], b_red[5];
 int i;

 if( !(R_fabs(area - other_area) <= SAME_LATTICE * other_area) ) return(0);
 sr_reduce_lattice(b, b_short);              /* the error is compared with the length */
 sr_reduce_lattice(other, b_red);
 for(i = 1; i <= 2; i ++)
 {
   const real length = R_hypot(b_short[i], b_short[i+2]);
   real x = b_short[i], y = b_short[i+2];

   if( sr_nearest_image(&x, &y, b_red) > SAME_LATTICE * length ) return(0);
 }
 return(1);
}

/* Give a warning if this line of the bulk file is a setting of the search: it is only read from the other file. */
static void sr_rdinp_check_bulk(const char *line)
{
 static const char *const keys[] = { "rm:", "zr:", "sz:", "sa:", "spn:", "spp:", "rft:", "rfr:" };
 size_t i;

 for(i = 0; i < sizeof(keys) / sizeof(keys[0]); i ++)
 {
   if( strncasecmp(line, keys[i], strlen(keys[i])) != 0 ) continue;
   fprintf(STDWAR, "* warning (sr_rdinp): \"%s\" in the file \"%s.bul\" has no effect, it must be in the file of "
           "the option -i: %.*s\n", keys[i], sr_project, (int)strcspn(line, "\r\n"), line);
 }
}

/* input buffers */
char buf[BUFSZ]; 
char atom_name[STRSZ];

static const char *sr_rdinp_basename(const char *path)
{
  const char *base = path;
  if (path == NULL) return "";
  for (const char *p = path; *p != '\0'; p++) {
    if (*p == '/' || *p == '\\') base = p + 1;
  }
  return base;
}

int sr_rdinp(
    const char *inp_file      /* input file containing start geometry and 
                                 control parameters for SEARCH. */
)

/***********************************************************************
 Read input for search from input file (and *.bul)
 
INPUT:
  char *inp_file - (input) input file containing start geometry and control
                 parameters for SEARCH.

DESIGN:

  Unlike in the CLEED program this input routine does not convert the
  parameters into atomic units (BOHR and HARTREE).

  currently recognized identifiers:
 
  'a1:','a2:' bulk unit cell parameters.
  'b1:','b2:' overlayer unit cell parameters.
  'm1:','m2:' superstr. matrix.
  'it:','ip:' angles of incidence.

!!!   The above parameters a1/2, b1/2, and m1/2 ip/it will be searched for in 
!!!   <inp_file> as well as in <sr_project>.bul. If they are found in both 
!!!   files <inp_file> is given priority.

  'po:' position and type of bulk atoms.

  'rm:' minimum radius.   ( name r_m : type name, min. radius)
  'zr:' range of z values.   ( z_min z_max : min./max. z value)

  'sr:' rotation symmetry ( n x_a y_a : degree, x/y coord of axis).
  'sm:' mirror symmetry
        ( x_d y_d x_p y_p : direction, x/y coord of point in mp.).
  'sz:' 1 = optimize only z coordinates; 0 = optimize all coordinates.
  'sa:' 1 = angle search is on; 0 = angle search is off.

  'spn:' number of parameters (n_par)
  'spp:' parameter reference list (n_atom x/y/z par_ref_list)
        
         An atomic coordinate x is calculated as x_0 plus the sum over
         x_par[i] * par[i], where x_par is the parameter reference list
         for this particular atom and par the list of (all) parameters.

  'rft:' R factor type (option -r of the R factor program)
  'rfr:' largest energy shift in both directions in eV (option -s of the R
         factor program)

  Each entry of atoms will contain:
    type: reference to list types.

    x,y,z: atom positions
    dr: vibrational amplitude (<dr^2>)

NOTE:

 sr_atoms and sr_search will be allocated in this function.

FUNCTION CALLS:

RETURN VALUES:

    1 if ok.
   -1 if failed (and EXIT_ON_ERROR is not defined)

***********************************************************************/

{

FILE *inp_stream;

int iaux;                     /* counter, dummy  variables */
int i_c, i_str;

int i_atoms, n_atoms;
int i_types, n_types;
int i_par, n_par;
int i_spp;                    /* number of spp lines */
int angle_lines;              /* 1: "it:", 2: "ip:" in *.bul */
int zr_lines;                 /* number of zr lines */

real temp;

real a1[4], a2[4];
real m_super[5];
real bul_lat[5];             /* superstructure lattice of the bulk file */
int is_one_file;             /* both inputs are in the same file */

real faux;                   /* dummy variable */
const char *site;            /* name of a site, and the rest of its line */
struct sratom_str *atom;     /* atom of the line */
real *paux;                  /* dummy pointer */

struct type_str
{
  char name[STRSZ];          /* atomic symbol */
  real r_min;                /* minimum radius (used in geometry assessment) */
};

struct type_str *types;      /* this vector of structure type_str is
                                used to read and treat the input atomic
                                properties */
/********************************************************************
  First: find project name
********************************************************************/

 #ifdef CONTROL_X
   fprintf(STDCTR,"(sr_rdinp): start of function\n");
 #endif

 const char *base = sr_rdinp_basename(inp_file);
 size_t prefix_len = 0;
 while (prefix_len < (size_t)(STRSZ - 1) &&
        base[prefix_len] != '\0' &&
        base[prefix_len] != '.')
 {
   prefix_len++;
 }

 for (i_str = 0; i_str < (int)prefix_len; i_str++) {
   sr_project[i_str] = base[i_str];
 }
 sr_project[i_str] = '\0';

 #ifdef CONTROL
   fprintf(STDCTR,"(sr_rdinp): project name = \"%s\"\n", sr_project);
 #endif


/********************************************************************
  Preset parameters
  - allocate atoms (1 unit) and type (2 units)
********************************************************************/

 sr_atoms = (struct sratom_str *)malloc( sizeof(struct sratom_str) );
 if( sr_atoms == NULL)
 { ALLERR("sr_atoms"); }
 n_atoms = 0;

 types = (struct type_str *)malloc( sizeof(struct type_str) );
 if( types == NULL)
 { ALLERR("types"); }
 types->name[0] = '\0';
 types->r_min = F_END_OF_LIST;
 n_types = 0;

 sr_search = (struct search_str *)malloc( sizeof(struct search_str) );
 if( sr_search == NULL)
 { ALLERR("sr_search"); }

 for(iaux = 0; iaux < (int)(sizeof(sr_search->b_lat) / sizeof(sr_search->b_lat[0])); iaux ++)
  sr_search->b_lat[iaux] = 0.;

 sr_search->sr_angle = 0; /* added for the angle search */
 sr_search->theta_0 = sr_search->phi_0 = 0.;
 angle_lines = 0;
 zr_lines = 0;
 sr_search->z_min = sr_search->z_max = 0.;
 sr_search->rgeo_min = 0.;
 sr_search->rtot_min = HUGE_VAL;
 sr_search->lost_min = 0.;
 sr_search->par_min = NULL;
 sr_search->z_only = 0;
 sr_search->rot_deg = 1;
 sr_search->rot_axis[1] = sr_search->rot_axis[2] = 0.;

 sr_search->mir_point[1] = sr_search->mir_point[2] = 0.;
 sr_search->mir_dir[1] = sr_search->mir_dir[2] = 0.;

 (void)snprintf(sr_search->rf_type, sizeof(sr_search->rf_type), "%s", RFAC_TYP);
 sr_search->rf_range = RFAC_SHIFT_RANGE;

 temp = DEF_TEMP;
 for(iaux = 0; iaux < (int)(sizeof(m_super) / sizeof(m_super[0])); iaux ++)
  m_super[iaux] = 0.;
 m_super[1] = m_super[4] = 1.;            /* as in the LEED programs */
 for(iaux = 0; iaux < (int)(sizeof(a1) / sizeof(a1[0])); iaux ++)
  a1[iaux] = a2[iaux] = 0.;

/* n_par != 0 indicates manual entry of parameter reference list */
 n_par = 0;
 i_spp = 0;


/********************************************************************
  START INPUT (*.bul)
  First try to read a1/a2, b1/b2, m1/m2 from <sr_project>.bul
********************************************************************/

 (void)snprintf(buf, sizeof(buf), "%s.bul", sr_project);
 check_input_files(buf, inp_file, BUFSZ);
 is_one_file = !strcmp(buf, inp_file) || same_file(buf, inp_file);
 #ifdef CONTROL_X
   fprintf(STDERR,"(sr_rdinp): open file \"%s\" \n", buf);
 #endif

 if( (inp_stream = fopen(buf, "r")) == NULL)
 {
   #ifdef ERROR
     fprintf(STDERR, " *** error (sr_rdinp):"
             " could not open file \"%s\"\n",buf);
   #endif
   #ifdef EXIT_ON_ERROR
     exit(1);
   #else
     return(-1);
   #endif
 }

 #ifdef CONTROL_X
   fprintf(STDERR, "(sr_rdinp): Search file \"%s\" for lattice parameters\n",
           buf);
 #endif

 while ( read_input_line(buf, BUFSZ, inp_stream) != NULL)
 {
   #ifdef CONTROL_X
     fprintf(STDCTR, "(sr_rdinp): %s", buf);
   #endif

/* find first non blank character */
   i_str = 0;
   check_input_line(buf+i_str);
   if(!is_one_file) sr_rdinp_check_bulk(buf+i_str);

/***********************************
a1 a2:  (*.bul)
  input of bulk unit cell parameters 
***********************************/
   if( !strncasecmp(buf+i_str,"a1:",3) )
   {
     #ifdef REAL_IS_DOUBLE
       if( sscanf(buf+i_str+3," %lf %lf %lf", a1+1, a1+2, a1+3) < 2)
     #endif
     #ifdef REAL_IS_FLOAT
       if( sscanf(buf+i_str+3," %f %f %f", a1+1, a1+2, a1+3) < 2)
     #endif
     {
     #ifdef ERROR
       fprintf(STDERR,
         "*** error (leed_inp_read_bul): nead at least x/y coordinates of a1\n");
     #endif
     #ifdef EXIT_ON_ERROR
       exit(1);
     #else
       return(-1);
     #endif
     }
   }  /* a1 */
   
   else if( !strncasecmp(buf+i_str,"a2:",3) )
   {
     #ifdef REAL_IS_DOUBLE
       if( sscanf(buf+i_str+3," %lf %lf %lf", a2+1, a2+2, a2+3) < 2)
     #endif
     #ifdef REAL_IS_FLOAT
       if( sscanf(buf+i_str+3," %f %f %f", a2+1, a2+2, a2+3) < 2)
     #endif
     {
       #ifdef ERROR
         fprintf(STDERR, "*** error (leed_inp_read_bul):"
                 " need at least x/y coordinates of a2\n");
       #endif
       #ifdef EXIT_ON_ERROR
         exit(1);
       #else
         return(-1);
       #endif
     }
   }  /* a2 */

/***********************************
b1 b2:  (*.bul)
  input of super structure unit cell parameters
***********************************/
   else if( !strncasecmp(buf+i_str,"b1:",3) )
   {
     #ifdef REAL_IS_DOUBLE
     if( sscanf(buf+i_str+3," %lf %lf",
         (sr_search->b_lat)+1, (sr_search->b_lat)+3 ) < 2)
     #endif
     #ifdef REAL_IS_FLOAT
     if( sscanf(buf+i_str+3," %f %f",
         (sr_search->b_lat)+1, (sr_search->b_lat)+3 ) < 2)
     #endif
     {
     #ifdef ERROR
       fprintf(STDERR,
         "*** error (leed_inp_read_bul): nead x/y coordinates of b1\n");
     #endif
     #ifdef EXIT_ON_ERROR
       exit(1);
     #else
       return(-1);
     #endif
     }
   } /* b1 */

   else if( !strncasecmp(buf+i_str,"b2:",3) )
   {
     #ifdef REAL_IS_DOUBLE
       if( sscanf(buf+i_str+3," %lf %lf",
           (sr_search->b_lat)+2, (sr_search->b_lat)+4 ) < 2)
     #endif
     #ifdef REAL_IS_FLOAT
       if( sscanf(buf+i_str+3," %f %f",
           (sr_search->b_lat)+2, (sr_search->b_lat)+4 ) < 2)
     #endif
       {
     #ifdef ERROR
       fprintf(STDERR,
         "*** error (leed_inp_read_bul): nead x/y coordinates of b2\n");
     #endif
     #ifdef EXIT_ON_ERROR
       exit(1);
     #else
       return(-1);
     #endif
       }
   } /* b2 */

/***********************************
m1 m2:  (*.bul)
  input of super structure matrix
  (use m_super as temporary storage)
***********************************/
   else if( !strncasecmp(buf+i_str,"m1:",3) )
   {
     #ifdef REAL_IS_DOUBLE
       sscanf(buf+i_str+3 ," %lf %lf", m_super+1, m_super+2);
     #endif
     #ifdef REAL_IS_FLOAT
       sscanf(buf+i_str+3 ," %f %f", m_super+1, m_super+2);
     #endif
   } /* m1 */

   else if( !strncasecmp(buf+i_str,"m2:",3) )
   {
     #ifdef REAL_IS_DOUBLE
           sscanf(buf+i_str+3 ," %lf %lf", m_super+3, m_super+4);
     #endif
     #ifdef REAL_IS_FLOAT
           sscanf(buf+i_str+3 ," %f %f", m_super+3, m_super+4);
     #endif
   } /* m2 */

/* Added for the angle search (SRP, GH/02.04.03) */

/***********************************
ip:  (*.bul)
  read phi_0 for the angle search
***********************************/

   else if( !strncasecmp(buf+i_str,"ip:",3) )
   {

     #ifdef REAL_IS_DOUBLE
       iaux = sscanf(buf+i_str+3 ," %lf",
     #endif
     #ifdef REAL_IS_FLOAT
       iaux = sscanf(buf+i_str+3 ," %f",
     #endif
            &(sr_search->phi_0) );
     angle_lines |= 2;

   } /* case ip */

/***********************************
it:  (*.bul)
  read theta_0 for the angle search
***********************************/

   else if( !strncasecmp(buf+i_str,"it:",3) )
   {

#ifdef REAL_IS_DOUBLE
     iaux = sscanf(buf+i_str+3 ," %lf",
#endif
#ifdef REAL_IS_FLOAT
     iaux = sscanf(buf+i_str+3 ," %f",
#endif
            &(sr_search->theta_0) );
     angle_lines |= 1;

   } /* case it */

 } /* while: read *.bul file for lattice parameters */

 if( R_hypot(sr_search->b_lat[1], sr_search->b_lat[3]) < GEO_TOLERANCE ) super_lattice(bul_lat, m_super, a1, a2);
 else for(iaux = 1; iaux <= 4; iaux ++) bul_lat[iaux] = sr_search->b_lat[iaux];

 fprintf(STDOUT,"\n");
 fclose(inp_stream);

/********************************************************************
  CONTINUE INPUT (*.inp file)
  Open and Read input file
********************************************************************/

 if( (inp_stream = fopen(inp_file, "r")) == NULL)
 {
#ifdef ERROR
   fprintf(STDERR,
  " *** error (sr_rdinp): could not open file \"%s\"\n",inp_file);
#endif
#ifdef EXIT_ON_ERROR
  exit(1);
#else
  return(-1);
#endif
 }

#ifdef CONTROL
 fprintf(STDCTR,"(sr_rdinp): Search file \"%s\" for other parameters\n",
         inp_file);
#endif

 while ( read_input_line(buf, BUFSZ, inp_stream) != NULL)
 {
#ifdef CONTROL_X
   fprintf(STDCTR,"(sr_rdinp): %s", buf);
#endif

/* find first non blank character */
   i_str = 0;
   check_input_line(buf+i_str);

/***********************************
a1 a2:
  input of bulk unit cell parameters 
***********************************/
   if( !strncasecmp(buf+i_str,"a1:",3) )
   {
#ifdef REAL_IS_DOUBLE
     if( sscanf(buf+i_str+3," %lf %lf %lf", a1+1, a1+2, a1+3) < 2)
#endif
#ifdef REAL_IS_FLOAT
     if( sscanf(buf+i_str+3," %f %f %f", a1+1, a1+2, a1+3) < 2)
#endif
     {
#ifdef ERROR
       fprintf(STDERR,
         "*** error (leed_inp_read_bul): need at least x/y coordinates of a1\n");
#endif
#ifdef EXIT_ON_ERROR
       exit(1);
#else
       return(-1);
#endif
     }
   }  /* a1 */
   
   else if( !strncasecmp(buf+i_str,"a2:",3) )
   {
#ifdef REAL_IS_DOUBLE
     if( sscanf(buf+i_str+3," %lf %lf %lf", a2+1, a2+2, a2+3) < 2)
#endif
#ifdef REAL_IS_FLOAT
     if( sscanf(buf+i_str+3," %f %f %f", a2+1, a2+2, a2+3) < 2)
#endif
     {
#ifdef ERROR
       fprintf(STDERR,
         "*** error (leed_inp_read_bul): need at least x/y coordinates of a2\n");
#endif
#ifdef EXIT_ON_ERROR
       exit(1);
#else
       return(-1);
#endif
     }
   }  /* a2 */

/***********************************
b1 b2:
  input of super structure unit cell parameters
***********************************/
   else if( !strncasecmp(buf+i_str,"b1:",3) )
   {
     #ifdef REAL_IS_DOUBLE
       if( sscanf(buf+i_str+3," %lf %lf",
           (sr_search->b_lat)+1, (sr_search->b_lat)+3 ) < 2)
     #endif
     #ifdef REAL_IS_FLOAT
       if( sscanf(buf+i_str+3," %f %f",
           (sr_search->b_lat)+1, (sr_search->b_lat)+3 ) < 2)
      #endif
       {
      #ifdef ERROR
       fprintf(STDERR,
         "*** error (leed_inp_read_bul): need x/y coordinates of b1\n");
      #endif
      #ifdef EXIT_ON_ERROR
       exit(1);
      #else
       return(-1);
      #endif
     }
   } /* b1 */

   else if( !strncasecmp(buf+i_str,"b2:",3) )
   {
     #ifdef REAL_IS_DOUBLE
       if( sscanf(buf+i_str+3," %lf %lf",
           (sr_search->b_lat)+2, (sr_search->b_lat)+4 ) < 2)
     #endif
     #ifdef REAL_IS_FLOAT
       if( sscanf(buf+i_str+3," %f %f",
           (sr_search->b_lat)+2, (sr_search->b_lat)+4 ) < 2)
     #endif
       {
     #ifdef ERROR
       fprintf(STDERR,
         "*** error (leed_inp_read_bul): need x/y coordinates of b2\n");
     #endif
     #ifdef EXIT_ON_ERROR
       exit(1);
     #else
       return(-1);
     #endif
     }
   } /* b2 */

/***********************************
m1 m2:
  input of super structure matrix
  (use m_super as temporary storage)
***********************************/
   else if( !strncasecmp(buf+i_str,"m1:",3) )
   {
     #ifdef REAL_IS_DOUBLE
       sscanf(buf+i_str+3 ," %lf %lf", m_super+1, m_super+2);
     #endif
     #ifdef REAL_IS_FLOAT
       sscanf(buf+i_str+3 ," %f %f", m_super+1, m_super+2);
      #endif
   } /* m1 */

   else if( !strncasecmp(buf+i_str,"m2:",3) )
   {
     #ifdef REAL_IS_DOUBLE
       sscanf(buf+i_str+3 ," %lf %lf", m_super+3, m_super+4);
     #endif
     #ifdef REAL_IS_FLOAT
       sscanf(buf+i_str+3 ," %f %f", m_super+3, m_super+4);
     #endif
   } /* m2 */

/***********************************
po:
  input of atom positions and types
  for variable atoms through 'po':
***********************************/
   else if( !strncasecmp(buf+i_str,"po:",3) )
   {

     struct sratom_str *new_atoms =
       (struct sratom_str *)realloc(sr_atoms, (n_atoms + 2) * sizeof(struct sratom_str));
     if (new_atoms == NULL)
     {
       ALLERR("sr_atoms");
     }
     sr_atoms = new_atoms;

   /* preset xyz_par with NULL ref and nref with I_END_OF_LIST */
     (sr_atoms+n_atoms)->x_par = NULL;
     (sr_atoms+n_atoms)->y_par = NULL;
     (sr_atoms+n_atoms)->z_par = NULL;

     (sr_atoms+n_atoms)->ref  = I_END_OF_LIST;
     (sr_atoms+n_atoms)->nref = I_END_OF_LIST;

     (void)sr_rdinp_word(buf+i_str+3 + strspn(buf+i_str+3, " \t"), buf);
     site = buf+i_str+3 + strspn(buf+i_str+3, " \t");
     atom = sr_atoms+n_atoms;
     if( !is_mixed_site(site) )
     {
       sr_rdinp_atom(site, buf, atom, &temp);
       (void)snprintf(atom->vibration, STRSZ, "dr1 %f", atom->dr);
     }
     else                                      /* once for each element, as if the others were not there */
     {
       const int n = count_elements(site, buf);
       char line[BUFSZ];
       size_t used = 0;

       for(i_c = 0; i_c < n; i_c ++)
       {
         (void)write_element_line(site, n, i_c, line, sizeof(line));
         sr_rdinp_atom(line, buf, atom, &temp);
         used += (size_t)snprintf(atom->vibration + used, STRSZ - used, (i_c == 0) ? "dr1 %f" : "/%f", atom->dr);
         if(used >= STRSZ) sr_rdinp_stop("a mixed site with too many elements", buf);
       }
       (void)snprintf(atom->name, STRSZ, "%.*s", (int)sr_rdinp_word(site, buf), site);
     }
     sr_rdinp_nd3(site, buf, atom->vibration);

  /* 
     Check type list for current atom name 
  */
     for(i_types = 0; i_types < n_types; i_types ++)
     {
       if(strcmp( (types+i_types)->name, (sr_atoms+n_atoms)->name ) == 0)
       { 
         (sr_atoms+n_atoms)->type = i_types;
         break; 
       }
     }

  /* 
     Include current atom name in type list if it was not in the old list 
  */
     if(i_types == n_types)
     {
       struct type_str *new_types =
         (struct type_str *)realloc(types, (n_types + 2) * sizeof(struct type_str));
       if (new_types == NULL)
       {
         ALLERR("types");
       }
       types = new_types;

       strcpy( (types+i_types)->name, (sr_atoms+n_atoms)->name);
       (types+i_types)->r_min = F_END_OF_LIST;

       (sr_atoms+n_atoms)->type = i_types;
       n_types ++;
       (types + n_types)->name[0] = '\0';
       (types + n_types)->r_min = F_END_OF_LIST;
     }

     fprintf(STDOUT,"po(%d)\n", n_atoms);
     n_atoms ++;
   } /* po */



/* Added for the angle search (SRP/25.03.03) */

/***********************************
ip:
  read phi_0 for the angle search 
  (Added on 25th March -03 by SRP)
***********************************/

   else if( !strncasecmp(buf+i_str,"ip:",3) )
   {

     #ifdef REAL_IS_DOUBLE
       iaux = sscanf(buf+i_str+3 ," %lf",
     #endif
     #ifdef REAL_IS_FLOAT
       iaux = sscanf(buf+i_str+3 ," %f",
     #endif
            &(sr_search->phi_0) );

   } /* case ip */

/***********************************
it:
  read theta_0 for the angle search
  (Added on 25th March -03 by SRP)
***********************************/

   else if( !strncasecmp(buf+i_str,"it:",3) )
   {

     #ifdef REAL_IS_DOUBLE
       iaux = sscanf(buf+i_str+3 ," %lf",
     #endif
     #ifdef REAL_IS_FLOAT
       iaux = sscanf(buf+i_str+3 ," %f",
     #endif
            &(sr_search->theta_0) );

   } /* case it */
/*
End of the bit for the angle search added
by SRP on 25th March -03. 
*/



/***********************************
rfr:
  input of shift range for R factor program
***********************************/
   else if( !strncasecmp(buf+i_str,"rfr:",4) )
   {
     if( (read_number(buf+i_str+4, " \t\r\n#", &(sr_search->rf_range)) == NULL) ||
         (sr_search->rf_range < 0.) || (sr_search->rf_range > 1000.) )
       sr_rdinp_stop("the largest energy shift in eV is expected", buf);
   }

/***********************************
rft:
  input of R factor type for R factor program
***********************************/
   else if( !strncasecmp(buf+i_str,"rft:",4) )
   {
     const char *text = buf + i_str + 4;

     text += strspn(text, " \t");             /* two characters, as in the R factor program */
     if( ((text[0] != 'r') && (text[0] != 'R')) || (text[1] == '\0') || (strchr("12bpsBPS", text[1]) == NULL) )
       sr_rdinp_stop("the type of the R factor must be r1, r2, rb, rp or rs", buf);
     (void)snprintf(sr_search->rf_type, sizeof(sr_search->rf_type), "r%c", tolower((unsigned char)text[1]));
   }

/***********************************
rm:
  input of min. radius for certain
  type.
***********************************/
   else if( !strncasecmp(buf+i_str,"rm:",3) )
   {

     const char *text = buf + i_str + 3;
     size_t length;

     text += strspn(text, " \t");
     length = sr_rdinp_word(text, buf);
     (void)snprintf(atom_name, sizeof(atom_name), "%.*s", (int)length, text);
     if( (length == 0) || (read_number(text + length, " \t\r\n#", &faux) == NULL) || (faux < 0.) )
       sr_rdinp_stop("the name of the atoms and their minimum radius are expected", buf);

  /* 
     Write the current r_min parameter to existing structure element in types
  */
     for(i_types = 0; i_types < n_types; i_types ++)
     {
       if(strcmp( (types+i_types)->name, atom_name ) == 0)
       {
         (types+i_types)->r_min = faux;
         break;
       }
     }

  /* 
     Include current type name in types if it was not in the old list 
  */
     if(i_types == n_types)
     {
       struct type_str *new_types =
         (struct type_str *)realloc(types, (n_types + 2) * sizeof(struct type_str));
       if (new_types == NULL)
       {
         ALLERR("types");
       }
       types = new_types;

       (void)snprintf((types + i_types)->name, sizeof((types + i_types)->name), "%s", atom_name);
       (types + i_types)->r_min = faux;
       n_types ++;
       (types + n_types)->name[0] = '\0';
       (types + n_types)->r_min = F_END_OF_LIST;
     }
   } /* rm */

/***********************************
sm:
  input of mirror plane
***********************************/
   else if( !strncasecmp(buf+i_str,"sm:",3) )
   {
     fprintf(STDWAR, "* warning (sr_rdinp): the mirror plane \"sm:\" has no effect in the search\n");
     if(n_par != 0)
     { ;
       #ifdef WARNING
         fprintf(STDWAR, "* warning (sr_rdinp):"
                 " ignore ''sm''-entry with n_par != 0 (spn)\n");
       #endif
     }
     else
     {
       #ifdef REAL_IS_DOUBLE
         iaux = sscanf(buf+i_str+3 ," %lf %lf %lf %lf",
       #endif
       #ifdef REAL_IS_FLOAT
         iaux = sscanf(buf+i_str+3 ," %f %f %f %f",
       #endif
                     (sr_search->mir_point)+1, (sr_search->mir_point)+2,
                     (sr_search->mir_dir)+1,   (sr_search->mir_dir)+2   );
     }
   } /* sm */

/***********************************
sr:
  input of rotation axis
***********************************/
   else if( !strncasecmp(buf+i_str,"sr:",3) )
   {
     if(n_par != 0)
     { ;
       #ifdef WARNING
         fprintf(STDWAR, "* warning (sr_rdinp):"
                " ignore ''sr''-entry with n_par != 0 (spn)\n");
       #endif
     }
     else
     {
       const char *text = buf + i_str + 3;

       if( !sr_rdinp_int(&text, &(sr_search->rot_deg)) || (sr_search->rot_deg < 1) ||
           (sr_search->rot_deg > 6) || (sr_search->rot_deg == 5) )
         sr_rdinp_stop("the rotation axis must be 1, 2, 3, 4 or 6", buf);
       sr_search->rot_axis[1] = sr_search->rot_axis[2] = 0.;
       text += strspn(text, " \t\r\n");
       if( (*text != '\0') && (*text != '#') &&
           ( ((text = read_number(text, " \t+-", (sr_search->rot_axis)+1)) == NULL) ||
             (read_number(text, " \t\r\n#", (sr_search->rot_axis)+2) == NULL) ) )
         sr_rdinp_stop("the position x y of the rotation axis is expected", buf);
     }
   } /* sr */

/***********************************
sz:
  z search only, xyz search
  set sr_search->z_only to 1 if no argument,
  to the argument value otherwise
***********************************/
   else if( !strncasecmp(buf+i_str,"sz:",3) )
   {
     if(n_par != 0)
     { ;
       #ifdef WARNING
         fprintf(STDWAR, "* warning (sr_rdinp): "
                 "ignore ''sz''-entry with n_par != 0 (spn)\n");
       #endif
     }
     else
     {
       sr_search->z_only = sr_rdinp_switch(buf+i_str+3, buf);
       #ifdef CONTROL
         if (sr_search->z_only) 
           fprintf(STDCTR, "(sr_rdinp):"
                   " Only variation of vertical parameters\n");
       #endif
     }
   } /* sz */

/***********************************
sa:
  1 = angle search on, 
  0 = angle search is off (default)
***********************************/
   else if( !strncasecmp(buf+i_str,"sa:",3) )
   {
       sr_search->sr_angle = sr_rdinp_switch(buf+i_str+3, buf);
       #ifdef CONTROL
         if (sr_search->sr_angle) 
           fprintf(STDCTR, "(sr_rdinp): Angle search is on\n");
       #endif
   } /* sa */


/***********************************
spn:
  number of parameters

  - set z_only to zero
***********************************/
   else if( !strncasecmp(buf+i_str,"spn:",4) )
   {
     const char *text = buf + i_str + 4;

     if( !sr_rdinp_int(&text, &n_par) || (n_par < 0) || (n_par > MAX_PAR) )
       sr_rdinp_stop("the number of parameters, 1000 at most, is expected", buf);
     if(i_spp > 0)
       sr_rdinp_stop("this line must be before the first line \"spp:\"", buf);
     sr_search->n_par = n_par;
     if(n_par > 0) sr_search->z_only = 0;
     #ifdef CONTROL_X
       fprintf(STDCTR, "(sr_rdinp): %d parameters specified\n", 
               sr_search->n_par);
     #endif
     fprintf(STDOUT,"spn(%d) ", sr_search->n_par);
   } /* spn */

/***********************************
spp:
  reference list for parameters
***********************************/
   else if( !strncasecmp(buf+i_str,"spp:",4) )
   {

/* check if number of parameters is defined */
     i_spp ++;
     if (n_par == 0) 
     {
       sr_rdinp_stop("the line \"spn:\" with the number of parameters is missing before this line", buf);
     }
     else
     {
       const char *text = buf + i_str + 4;

       paux = (real *)calloc( (n_par +1), sizeof(real) );
       if(paux == NULL) { ALLERR("paux"); }

/* read first item: number of atom ('-' means last atom) */
       text += strspn(text, " \t");
       if( (*text == '-') && (n_atoms > 0) && ((text[1] == ' ') || (text[1] == '\t')) )
       {
         i_atoms = n_atoms - 1;
         text ++;
       }
       else if( (*text >= '0') && (*text <= '9') && sr_rdinp_int(&text, &i_atoms) )
       {
         if(i_atoms >= n_atoms)
           sr_rdinp_stop("there is no atom with this number (counted from 0) in the lines \"po:\" before", buf);
       }
       else
         sr_rdinp_stop("the number of an atom or \"-\" is expected first", buf);

/* read and store 2nd item: xyz */
       text += strspn(text, " \t");
       i_c = (unsigned char)*text;
       if( (*text != '\0') && (strchr("xyz", *text) != NULL) && (strchr(" \t\r\n", text[1]) != NULL) )
         text ++;
       else
         sr_rdinp_stop("x, y or z is expected behind the number of the atom", buf);

/* read parameter reference list */
       for( i_par = 1; ; i_par ++)
       {
         real value;
         const char *next = read_number(text, " \t\r\n#!;", &value);

         if(next == NULL) break;
         if(i_par <= n_par) paux[i_par] = value; /* missing ones are 0, more have no effect */
         text = next;
       }
       text += strspn(text, " \t");
       /* a comment must begin with one of these characters, otherwise it can be a wrong number */
       if( (i_par == 1) || (strchr("\r\n#!;", *text) == NULL) )
         sr_rdinp_stop("a coefficient is missing or not complete", buf);

/* copy paux into respective parameter list */
       if(i_c == 'x')
       {
         if((sr_atoms+i_atoms)->x_par != NULL) free((sr_atoms+i_atoms)->x_par);
         (sr_atoms+i_atoms)->x_par = paux;
         fprintf(STDOUT,"spp(%dx) ", i_atoms);
       }

       if(i_c == 'y')
       {
         if((sr_atoms+i_atoms)->y_par != NULL) free((sr_atoms+i_atoms)->y_par);
         (sr_atoms+i_atoms)->y_par = paux;
         fprintf(STDOUT,"spp(%dy) ", i_atoms);
       }

       if(i_c == 'z')
       {
         if((sr_atoms+i_atoms)->z_par != NULL) free((sr_atoms+i_atoms)->z_par);
         (sr_atoms+i_atoms)->z_par = paux;
         fprintf(STDOUT,"spp(%dz) ", i_atoms);
       }
     } /* else n_par != 0 */
   } /* spp */

/***********************************
zr:
  Input of min. and max z value
***********************************/
   else if( !strncasecmp(buf+i_str,"zr:",3) )
   {

     #ifdef REAL_IS_DOUBLE
       iaux = sscanf(buf+i_str+3 ," %lf %lf",
     #endif
     #ifdef REAL_IS_FLOAT
       iaux = sscanf(buf+i_str+3 ," %f %f",
     #endif
            &(sr_search->z_min), &(sr_search->z_max) );
     if( (iaux != 2) || (sr_search->z_min > sr_search->z_max) )
       sr_rdinp_stop("the smallest and the largest z are expected", buf);
     zr_lines ++;

   } /* case zr */

/***********************************************************************
  The following characters indicate Comments not to be stored and
  new line characters.
  print warning for not recognized key words
***********************************************************************/
   else if( (*(buf+i_str) != '#' ) && 
            (*(buf+i_str) != '\r') &&
            (*(buf+i_str) != '\n') &&
            !(is_one_file && has_leed_keyword(buf+i_str)) )      /* a line for the LEED program */
   {
     #ifdef WARNING
       fprintf(STDWAR, "* warning (sr_rdinp):"
               " could not interpret line \n\t%s\t(in file \"%s\")\n",
               buf, inp_file);
     #endif
     ;
   }
 }   /* while: read input file */

 fprintf(STDOUT,"\n");


/************************************************************************
  END OF INPUT
  Close input file.
  Terminate lists.
*************************************************************************/

 fclose(inp_stream);

 (types+n_types)->name[0] = '\0';
 (types+n_types)->r_min = F_END_OF_LIST;
 (sr_atoms+n_atoms)->type   = I_END_OF_LIST;
 (sr_atoms+n_atoms)->name[0] = '\0';
 (sr_atoms+n_atoms)->x_par = NULL;
 (sr_atoms+n_atoms)->y_par = NULL;
 (sr_atoms+n_atoms)->z_par = NULL;
 (sr_atoms+n_atoms)->dr_par = NULL;
 (sr_atoms+n_atoms)->ref = I_END_OF_LIST;
 (sr_atoms+n_atoms)->nref = I_END_OF_LIST;

/************************************************************************
*************************************************************************

  Start processing input data if there were any atoms (n_atoms > 0)

**************************************************************************
**************************************************************************/

 #ifdef CONTROL
   fprintf(STDCTR, "(sr_rdinp): start processing input data:\n");
   fprintf(STDCTR, "\tNo of atoms = %d\n", n_atoms);
   fprintf(STDCTR, "\tz_min = %.3f, z_max = %.3f\n", 
           sr_search->z_min, sr_search->z_max);
   fprintf(STDCTR, "\trf_type = \"%s\", rf_range = %.2f\n", 
           sr_search->rf_type, sr_search->rf_range);
 #endif

/* Without these lines the search would run without a useful result */
 if(zr_lines == 0)
 {
   fprintf(STDERR, "*** error (sr_rdinp): the line \"zr: <z_min> <z_max>\" with the range of z for the atoms (po) "
           "is missing in \"%s\"\n", inp_file);
   exit(1);
 }
/* sr_mkinp writes the angles into these lines; it turns phi by 180 deg if theta is negative */
 iaux = (sr_search->sr_angle || (sr_search->theta_0 != 0.)) ? 1 : 0;
 if( sr_search->sr_angle || (sr_search->phi_0 != 0.) || (sr_search->theta_0 < 0.) ) iaux |= 2;
 if(iaux & ~angle_lines)
 {
   fprintf(STDERR, "*** error (sr_rdinp): the angles of incidence have no effect without the lines \"it:\" and "
           "\"ip:\" in \"%s.bul\"\n", sr_project);
   exit(1);
 }
 if( !(R_fabs(sr_search->phi_0) <= MAX_PHI) || !(R_fabs(sr_search->theta_0) < MAX_THETA) )
 {
   fprintf(STDERR, "*** error (sr_rdinp): the angles of incidence it = %.6g and ip = %.6g are not possible: "
           "it must be between -%.3f and %.3f and ip between -%.0f and %.0f\n",
           sr_search->theta_0, sr_search->phi_0, MAX_THETA, MAX_THETA, MAX_PHI, MAX_PHI);
   exit(1);
 }

 if(n_atoms == 0)
 {
   #ifdef ERROR
     fprintf(STDERR,
             "*** error (sr_rdinp): no atoms found\n");
   #endif
   #ifdef EXIT_ON_ERROR
     exit(1);
   #else
     return(-1);
   #endif
 }

/************************************************************************
   Copy r_min for all atoms from type list
*************************************************************************/

 for(i_atoms = 0; i_atoms < n_atoms; i_atoms ++)
 {
   i_types = (sr_atoms+i_atoms)->type;
/* a mixed site without a radius of its own: the largest one of its elements */
   if( IS_EQUAL_REAL((types+i_types)->r_min, F_END_OF_LIST) && is_mixed_site((types+i_types)->name) )
   {
     mixed_element_t element;

     site = (types+i_types)->name;
     do
     {
       site = read_element(site, &element);
       for(i_par = 0; i_par < n_types; i_par ++)
         if( !strncmp((types+i_par)->name, element.name, (size_t)element.length) &&
             ((types+i_par)->name[element.length] == '\0') ) break;
       if( (i_par < n_types) && !IS_EQUAL_REAL((types+i_par)->r_min, F_END_OF_LIST) )
         (types+i_types)->r_min = MAX((types+i_types)->r_min, (types+i_par)->r_min);
       #ifdef WARNING
       else if( !is_vacancy(&element) )
         fprintf(STDWAR, "* warning (sr_rdinp): no minimum radius for \"%.*s\" in the mixed site %s\n",
                 element.length, element.name, (types+i_types)->name);
       #endif
     } while(*site++ == '+');
   }

   if( IS_EQUAL_REAL((types+i_types)->r_min, F_END_OF_LIST) )
   {
     #ifdef WARNING
       fprintf(STDWAR, "* warning (sr_rdinp): no min. r available for atom "
               "type %s (zero will be used instead)\n", (types+i_types)->name);
     #endif
     (types+i_types)->r_min = 0.;
   }
   (sr_atoms+i_atoms)->r_min = (types+i_types)->r_min;
 }

/************************************************************************
  The input of the superstructure unit cell parameters can either be
  done through 'a1:'/'a2:' and the superstructuer matrix 'm1:'/'m2:' or
  directly through 'b1:'/'b2:'. (The latter overwrites the first).
   
  Calculate b_lat if the first input type was used.
  Determine max. x/y search range from b_lat.
*************************************************************************/

 if( R_hypot(sr_search->b_lat[1], sr_search->b_lat[3]) < GEO_TOLERANCE)
 {

/*
  There was no input of superstructure lattice vectors
  => use matrix to calculate them. b_t = m*a_t
*/
   if( (R_hypot(a1[1], a1[2]) < GEO_TOLERANCE) ||
       (R_hypot(a2[1], a2[2]) < GEO_TOLERANCE)  )
   {
     #ifdef ERROR
       fprintf(STDERR, "*** error (sr_rdinp):"
                " Cannot determine lattice parameters\n");
     #endif
     #ifdef EXIT_ON_ERROR
       exit(1);
     #else
       return(-1);
     #endif
   }
  
   super_lattice(sr_search->b_lat, m_super, a1, a2);
 }  /* no b defined */

 /* the LEED program only reads the lattice from the bulk file */
 if( (R_hypot(bul_lat[1], bul_lat[3]) > GEO_TOLERANCE) && !is_same_lattice(sr_search->b_lat, bul_lat) )
   fprintf(STDWAR, "* warning (sr_rdinp): the lattice vectors of \"%s\", (%.3f, %.3f) and (%.3f, %.3f), are only used "
           "for the symmetry and the distances of the atoms. The LEED program uses those of \"%s.bul\": (%.3f, %.3f) "
           "and (%.3f, %.3f). The search is wrong if these are not the same\n", inp_file,
           sr_search->b_lat[1], sr_search->b_lat[3], sr_search->b_lat[2], sr_search->b_lat[4], sr_project,
           bul_lat[1], bul_lat[3], bul_lat[2], bul_lat[4]);

 #ifdef CONTROL
   fprintf(STDCTR, "(sr_rdinp): b1 = (%6.3f,%6.3f)\n",
                 sr_search->b_lat[1], sr_search->b_lat[3]);
   fprintf(STDCTR, "(sr_rdinp): b2 = (%6.3f,%6.3f)\n",
                 sr_search->b_lat[2], sr_search->b_lat[4]);
 #endif

 sr_search->x_max =
   (fabs(sr_search->b_lat[1]) > fabs(sr_search->b_lat[2]))
     ? fabs(sr_search->b_lat[1])
     : fabs(sr_search->b_lat[2]);
 sr_search->x_min = - sr_search->x_max;

 sr_search->y_max =
   (fabs(sr_search->b_lat[3]) > fabs(sr_search->b_lat[4]))
     ? fabs(sr_search->b_lat[3])
     : fabs(sr_search->b_lat[4]);
 sr_search->y_min = - sr_search->y_max;

 #ifdef CONTROL
   fprintf(STDCTR, "(sr_rdinp): x_min/max = %6.3f/%6.3f\n",
                 sr_search->x_min, sr_search->x_max);
   fprintf(STDCTR, "(sr_rdinp): y_min/max = %6.3f/%6.3f\n",
                 sr_search->y_min, sr_search->y_max);
 #endif

/************************************************************************
  Symmetry:

  - if n_par == 0: create parameter reference list according to the
    symmetry parameters given in the input file.
  - if n_par != 0: go through the x/y/z_par vectors and reset them to 
    zero if they have not been specified during read in.
*************************************************************************/

 if(n_par == 0)
 {
   #ifdef CONTROL
     fprintf(STDCTR, "(sr_rdinp): rot_deg = %d, axis = (%6.3f,%6.3f)\n",
           sr_search->rot_deg, sr_search->rot_axis[1], sr_search->rot_axis[2]);
   #endif
   n_par = sr_ckrot(sr_atoms, sr_search);
 }
 else
 {
   #ifdef CONTROL_X
     fprintf(STDCTR, "(sr_rdinp): n_par = %d, n_atoms = %d\n", n_par, n_atoms);
   #endif
   sr_ckdouble(sr_atoms, sr_search);
   for(i_atoms = 0; i_atoms <= n_atoms; i_atoms ++)
   {
     #ifdef CONTROL_X
       fprintf(STDCTR, "(sr_rdinp): i_atoms = %d", i_atoms);
     #endif
     fprintf(STDCTR, "x\n");
     if( (sr_atoms+i_atoms)->x_par == NULL )
       (sr_atoms+i_atoms)->x_par = (real *)cleed_need(calloc( (n_par +1), sizeof(real) ));
     fprintf(STDCTR, "y\n");
     if( (sr_atoms+i_atoms)->y_par == NULL )
       (sr_atoms+i_atoms)->y_par = (real *)cleed_need(calloc( (n_par +1), sizeof(real) ));
     fprintf(STDCTR, "z\n");
     if( (sr_atoms+i_atoms)->z_par == NULL )
       (sr_atoms+i_atoms)->z_par = (real *)cleed_need(calloc( (n_par +1), sizeof(real) ));
   }
 }

 #ifdef CONTROL
   fprintf(STDCTR,"\n(sr_rdinp): %d parameters, atoms:\n", n_par);
   for(i_atoms = 0; i_atoms < n_atoms; i_atoms ++)
   {
     fprintf(STDCTR,"\n%d \"%s\" (%6.3f, %6.3f, %6.3f) ref: %d nref: %d",
             i_atoms, (sr_atoms + i_atoms)->name,
             (sr_atoms + i_atoms)->x, (sr_atoms + i_atoms)->y, 
             (sr_atoms + i_atoms)->z, 
             (sr_atoms + i_atoms)->ref, (sr_atoms + i_atoms)->nref);
     fprintf(STDCTR,"\n\tr_min: %6.3f", (sr_atoms + i_atoms)->r_min);

     if(!sr_search->z_only)
     {
       fprintf(STDCTR,"\n\tx_par: ");
       for(i_par = 1; i_par <= n_par; i_par ++)
       { 
         fprintf(STDCTR,"%6.3f, ", (sr_atoms+i_atoms)->x_par[i_par]); 
       }
       fprintf(STDCTR,"\n\ty_par: ");
       for(i_par = 1; i_par <= n_par; i_par ++)
       { 
         fprintf(STDCTR,"%6.3f, ", (sr_atoms+i_atoms)->y_par[i_par]); 
       }
     }
     fprintf(STDCTR,"\n\tz_par: ");
     for(i_par = 1; i_par <= n_par; i_par ++)
     {
       fprintf(STDCTR,"%6.3f, ", (sr_atoms+i_atoms)->z_par[i_par]); 
     }
     fprintf(STDCTR,"\n");
   } 
   fprintf(STDCTR,"\n(sr_rdinp): n_par = %d", n_par);
   fprintf(STDCTR,"\n(sr_rdinp): return\n");
 #endif

/* increment n_par by 2 for angle search */
 if(sr_search->sr_angle)
 {
   sr_search->n_par_geo   = sr_search->n_par;
   sr_search->i_par_theta = sr_search->n_par_geo+1;
   sr_search->i_par_phi   = sr_search->n_par_geo+2;
   sr_search->n_par += 2;
   n_par += 2;
 }
 else
 {
   sr_search->n_par_geo = sr_search->n_par;
   sr_search->i_par_phi   = 0;
   sr_search->i_par_theta = 0;
 }

 return(n_par);
}
