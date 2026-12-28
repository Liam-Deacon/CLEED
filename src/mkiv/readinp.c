
/***************************************************************************
    
             File Name: readinp.c
    
***************************************************************************/

/**************************************************************************/
#include <ctype.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mkiv.h"
#include "inputs.h"
/**************************************************************************/

int readinp(int verb, char *inp_path, char *param_path, char *ref_name, 
            char *mask_name, int *nstart, int *nstop, int *n_step, 
            struct coord *cen, float *router, float *rinner, int *bg, 
            int *smooth, float *kpl_10, int *ndom, struct domain superlat[], 
            int *ndesi, struct lindex desi[], int *nref, struct lindex ref[], 
            int *nexcl, struct lindex excl[] )

/****************************************************************************
  CS/7.9.93

 Purpose:
  readinp reads some necessary data statements from the file mkiv.inp
  if variables don't occur in the input file, defaults are taken instead.
  Wrong input: an error message, and the program stops.

  mask_name: name of the mask from the command line, or an empty string. In
  this case the name in the file is taken, if there is one.

 Return value: 1 if H_CENTER, V_CENTER and ROUTER are in the file, otherwise 0

****************************************************************************/

{
    int i, nndom = 0, screen = 0;
    float fac, interim;
    char buf[STRSZ], var[STRSZ], mask[STRSZ] = "", *ending;
    FILE *fp;

/***************************************************************************/

    /* Preset variables */

    *nstart	= 40;
    *nstop = 400;
    *n_step	= 1;
    cen->xx	= 250;
    cen->yy	= 250;
    *router	= 230;
    *rinner	= 0;
    *bg = 2;
    *smooth = -1;
    *kpl_10 = 2.6771;
    *ndom = 0;

    /* Open statement */
    fp = fopen(inp_path,"r");
    if (fp == NULL) 
    {
        fprintf(stderr, "***error (readinp): failed to open '%s'\n", 
                inp_path);
        exit(1);
    }
    else  
        printf("\nreading input from \"%s\":\n", inp_path);
     
    /* Read data */

    while ( fgets(buf,STRSZ,fp)!=NULL && *buf!='.' ) {
        if ( ispunct((unsigned char)buf[strspn(buf, " \t")]) ) continue;
        if ( sscanf(buf,"%2047s", var) != 1 ) continue;      /* empty line */
        buf[strcspn(buf, "\r\n")] = '\0';

        for ( i=0; i<INP_MAX; i++)
            if ( ! strncasecmp( var, INP[i], INP_LEN ) ) break;

        switch (i+1) 
        {
            case  1 :
            case  2 :  if (sscanf( buf, "%*s %2047s", (i == 0) ? ref_name : mask) != 1)
                           mkiv_error("%s: name of a file expected in line '%s'", inp_path, buf);
                       break;
            case  3 :  *nstart = line_integer(inp_path, buf); break;
            case  4 :  *nstop = line_integer(inp_path, buf); break;
            case  5 :  *n_step = line_integer(inp_path, buf); break;
            case  6 :  cen->xx = (int)floor(line_value(inp_path, buf) + .5); screen |= 1; break;
            case  7 :  cen->yy = (int)floor(line_value(inp_path, buf) + .5); screen |= 2; break;
            case  8 :  *router = line_value(inp_path, buf); screen |= 4; break;
            case  9 :  *rinner = line_value(inp_path, buf); break;
            case 10 :  *bg = line_integer(inp_path, buf); break;
            case 11 :  *smooth = line_integer(inp_path, buf); break;
            case 12 :  *kpl_10 = line_value(inp_path, buf); break;
            case 13 :  *ndom = line_integer(inp_path, buf); break;
            case 14 :  if (nndom >= D_MAX)
                           mkiv_error("%s: more than %d domains", inp_path, D_MAX);
                       getdomain( inp_path, buf, &superlat[nndom++]); break;
            case 15 :  *ndesi = line_integer(inp_path, buf);
                       getindices( fp, inp_path, *ndesi, desi, nref, 
                                   ref, nexcl, excl); break;
            default :  mkiv_error("%s: wrong arguments in line '%s'%s", inp_path, buf,
                                  (isdigit((unsigned char)*var) || var[1] == '\0') ?
                                  " (more spots than NDESIRE?)" : "");
        }
    }
    fclose(fp);

    /* Check the data */
    ending = strrchr(ref_name, '.');
    if (*ref_name == '\0') mkiv_error("%s: REF_NAME is missing", inp_path);
    if (ending == NULL || strpbrk(ending, "/\\") != NULL)
        mkiv_error("%s: REF_NAME '%s' has no ending for the number of the image", inp_path, ref_name);
    if (*nstart < 1 || *nstop < 1)
        mkiv_error("%s: NSTART and NSTOP are energies and must be greater than 0", inp_path);
    if (*n_step == 0 || (*nstart < *nstop && *n_step < 0) || (*nstart > *nstop && *n_step > 0))
        mkiv_error("%s: NSTEP %d does not lead from NSTART %d to NSTOP %d", inp_path, 
                   *n_step, *nstart, *nstop);
    if (*bg < 2)
        mkiv_error("%s: BACKGROUND must be 2 (subtract it) or 3 (do not subtract it)", inp_path);
    if (*kpl_10 <= 0.) mkiv_error("%s: KP_LEN_10 must be greater than 0", inp_path);
    if (nndom < *ndom || *ndom < 0)
        mkiv_error("%s: NDOM is %d, but there are %d lines with DOMAIN", inp_path, *ndom, nndom);
    if (nndom > *ndom)
        fprintf(stderr, "***warning: NDOM is %d in '%s', but there are %d lines with DOMAIN: "
                "the last ones are ignored\n", *ndom, inp_path, nndom);
    for (i=0; i<*ndom; i++)
        if (fabs(superlat[i].lind11 * superlat[i].lind22 -
                 superlat[i].lind12 * superlat[i].lind21) < TOLERANCE)
            mkiv_error("%s: the determinant of a DOMAIN is 0", inp_path);
    if (*mask_name == '\0') strcpy(mask_name, mask);

    /* The program stops at the first image which is missing */
    use_file(ref_name, "reference image", 0);
    if (*mask_name != '\0') use_file(mask_name, "mask", 0);
    for (i = *nstart; (*n_step > 0) ? (i <= *nstop) : (i >= *nstop); i += *n_step) {
        if (!file_exists(filename(buf, STRSZ, ref_name, i))) break;
        use_file(buf, "image", 0);
    }

    file_backup(param_path);
    fp = fopen(param_path, "w");
    if (fp == NULL) 
        mkiv_error("cannot write '%s'", param_path);
    else {
        VPRINT("writing parameter input-values to '%s'\n\n", param_path);
        fprintf(fp,"ref_name = %s \n", ref_name);
        fprintf(fp,"mask_name = %s \n", mask_name);
        fprintf(fp,"nstart = %d \n", *nstart);
        fprintf(fp,"nstop = %d \n", *nstop);
        fprintf(fp,"n_step = %d \n", *n_step);
        fprintf(fp,"center = (%d,%d) \n", cen->xx, cen->yy);
        fprintf(fp,"router = %.0f \n",*router);
        fprintf(fp,"rinner = %.0f \n", *rinner);
        fprintf(fp,"bg = %s \n", (*bg==2)?"YES":"NO");
        fprintf(fp,"smooth = %d \n", *smooth);
        fprintf(fp,"kp_len_10 = %f \n", *kpl_10);
        fprintf(fp,"ndom = %d \n", *ndom);
        for ( i=0; i<*ndom; i++)  
            fprintf(fp,"%f %f %f %f \n", 
                    superlat[i].lind11, superlat[i].lind12,
                    superlat[i].lind21, superlat[i].lind22);
        fprintf(fp,"ndesi = %d \n", *ndesi);
        for ( i=0; i<*ndesi && i<9; i++)
            fprintf(fp,"%f %f \n", desi[i].lind1, desi[i].lind2);
        if ( i<*ndesi ) fprintf(fp,"\t.\n\t.\n\t.\n\n");
        if (fclose(fp) != 0) mkiv_error("cannot write '%s'", param_path);
    }

    printf("Total of %d spots.\n",*ndesi);
    if (*nref > 2)  printf("%d spots used for recalibration;\n", *nref);
    else            printf("Recalibration with most intense spots;\n");
    printf(" %d spots are left out.\n", *nexcl);

    /* inversion of superlattice matrices */

    for (i=0; i<*ndom; i++) {
        fac = superlat[i].lind11 * superlat[i].lind22 -
              superlat[i].lind12 * superlat[i].lind21;
        interim = superlat[i].lind11;
        superlat[i].lind11 =  superlat[i].lind22 / fac;
        superlat[i].lind22 =  interim / fac;
        interim = superlat[i].lind12;
        superlat[i].lind12 = -superlat[i].lind21 / fac;
        superlat[i].lind21 = -interim / fac;
    }
    
    return (screen == 7);
}


/***************************************************************************/
double line_value(const char *path, const char *line)
/***************************************************************************/
/* Number behind the name in a line of an input file. Text behind it is ignored; a blank must be
   between them, except before '>' or '#'. */
{
    char text[STRSZ], *end;
    double value = 0.;

    if ( sscanf( line, "%*s %2047s", text) != 1 ) *text = '\0';
    value = strtod( text, &end );
    if ( end == text || (*end != '\0' && *end != '>' && *end != '#') || !(fabs(value) < 1e9) )
        mkiv_error("%s: number expected in line '%s'", path, line);
    return value;
}

/***************************************************************************/
int line_integer(const char *path, const char *line)
/***************************************************************************/
{
    double value = line_value( path, line );

    if ( value != floor(value) )
        mkiv_error("%s: integer expected in line '%s'", path, line);
    return (int)value;
}

/***************************************************************************/
int getdomain (const char *path, const char *buffer, struct domain *superlat)
/***************************************************************************/
{
    if ( sscanf( buffer, "%*s %f %f %f %f",
          &superlat->lind11,
          &superlat->lind12,
          &superlat->lind21,
          &superlat->lind22 ) != 4 )
        mkiv_error("%s: four numbers expected in line '%s'", path, buffer);
          
   return 0;
}

/***************************************************************************/
int getindices(FILE *fp, const char *path, int ndesi, struct lindex desi[], 
               int *nref, struct lindex ref[], int *nexcl, 
               struct lindex excl[])
/***************************************************************************/
/* read the lines with the spots behind NDESIRE; empty lines and lines with '#' 
   between them are comments */
{
    char buffer[STRSZ], *text, mark;
    int j;

    if ( ndesi < 0 || ndesi > I_MAX )
        mkiv_error("%s: NDESIRE must be a number from 0 to %d", path, I_MAX);
    *nref = *nexcl = 0;
    for ( j=0; j<ndesi; j++) {
        do {
            if ( fgets(buffer, STRSZ, fp) == NULL )
                mkiv_error("%s: NDESIRE is %d, but only %d spots follow", path, ndesi, j);
            buffer[strcspn(buffer, "\r\n")] = '\0';
            text = buffer + strspn(buffer, " \t");
        } while ( *text == '\0' || *text == '#' );

        mark = tolower((unsigned char)*text);
        if ( mark == 'r' || mark == 'i' || mark == 'e' ) text++;
        if ( sscanf( text, "%f %f", &desi[j].lind1, &desi[j].lind2) != 2 )
            mkiv_error("%s: indices of a spot expected in line '%s'", path, buffer);
        if ( mark == 'r' ) ref[(*nref)++] = desi[j];
        if ( mark == 'i' || mark == 'e' ) excl[(*nexcl)++] = desi[j];
    }
    
    return 0;
}
/***************************************************************************/
