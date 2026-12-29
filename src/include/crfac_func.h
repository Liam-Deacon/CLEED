/*********************************************************************
GH/11.08.95

functions used for the r-factor program
*********************************************************************/

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
extern "C" {
#endif

#ifndef CRFAC_FUNC_H
#define CRFAC_FUNC_H

/* low level input */
int    bgets( char *, long, long, char *); /* get string from buffer */
char * file2buffer( char *);               /* copy file to buffer */ 

/* count lines (all in file rflines.c) */
int   rf_lines( char *);                   /* count lines */
int   rf_clines( char *);                  /* count comment lines */
int   rf_nclines( char *);                 /* count data lines */
int   rf_blank( const char *);              /* check for blank lines */


/* high level input/output */
struct crargs cr_rdargs (int, char * *);                       /* read argument list */
struct crivcur *cr_input( char *, char *, const char *, const char *, int);  /* read control file */
void cr_format_iv_filename( char *, size_t, const char *, int, char);  /* names of the files of the option -w */
struct crelist *cr_rdcleed( struct crivcur *, char *, char *, int); /* input of theor. data */
struct crelist *cr_rdexpt( struct crivcur *, char *);          /* input of expt. data */
int  cr_intindl( char *, struct rfspot *, int);                /* line interpreter */

/* data output */
/*
int cr_output(struct crargs * ,  struct rfrfac * , int , int);
*/
                                           /* general output function */
int rf_ctr2out(char *, FILE * );           /* copy control file to output */


/* help etc. */
char * rf_version( char * );               /* current program version */
void rf_help(FILE *output);                /* help function */
void rf_info();                            /* version information, etc. */

/* 
 sort, spline, smooth 
*/
int cr_prepare( struct crivcur *, real, FILE *);  /* all of the following for both curves */
int cr_part( const struct crelist *, int, real);
                                           /* number of points before a gap */
int cr_sort( struct crivcur *);           /* sort theoretical IV curve */
int cr_lorentz( struct crivcur * , real, char *);
                                           /* smooth IV curves */
int  cr_spline(struct crelist *, int ); /* prepare cubic spline */
real cr_splint(real, struct crelist *, int ); /* prepare cubic spline */

/*
 r_factors
*/
int cr_mklide(real *, real *, real *, real , real,
              struct crelist *, int , struct crelist *, int );
int cr_mklist(real *, real *, real *, real , 
              struct crelist *, int , struct crelist *, int );
                                                /* prepare comparison */
real cr_width( const real *, int);         /* weight of a point in an integral over the common energies */
real cr_r1( const real *, const real *, const real *);            /* R1 factor */
real cr_r2( const real *, const real *, const real *);            /* R2 factor */
real cr_rb( const real *, const real *, const real *);            /* Rb1 factor */
real cr_rp( const real *, const real *, const real *, real );     /* Pendry's R factor */
real cr_rs( const real *, const real *, const real *, real );     /* R_S factor */

real cr_rmin( struct crivcur *, const struct crargs *, real *, real *, real *);
int  cr_beam_exists( real *, real );            /* leave out energies below the threshold */
real cr_lost_beams( const struct crivcur *, real, FILE *);
int  cr_best_shift( const struct crivcur *, const struct crargs *, FILE *, real *, real *, real *);


#endif /* CRFAC_FUNC_H */

#ifdef __cplusplus /* If this is a C++ compiler, use C linkage */
}
#endif
