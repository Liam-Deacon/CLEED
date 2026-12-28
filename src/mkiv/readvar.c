
/**************************************************************************<
    >
    >         File Name: readvar.c
    >
>**************************************************************************/

/**************************************************************************/
#include <ctype.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mkiv.h"
#include "variables.h"
#include "file_functs.h"
/**************************************************************************/

int readvar(int verb, char *var_path, char *param_path,
        float *cos_min, float *cos_max, float *verh, 
        float *acci, float *accb, int *distance, int *update, int *step, 
        int *trip_max, float *scale_min, float *range_min, float *s2n_good, 
        float *s2n_bad, int *ref_min, float *sec_range, float *s2n_ref, 
        float *ref_dev, float *bas_rat, float *range, struct vector *scale, 
        float *angle, float *ratio)

/****************************************************************************
  CS/30.7.93  

 Purpose:
  readvar reads some necessary data statements from the file mkiv.var
  if variables don't occur in the input file, defaults are taken instead.
  Wrong input: an error message, and the program stops.

****************************************************************************/

{

    int i;
    char buf[STRSZ], var[STRSZ];
    FILE *fvar, *fparam;

/***************************************************************************/

    /* Preset variables, default values */
    *cos_min = .6;
    *cos_max = .9;
    *verh = 1.5;
    *acci = .9;
    *accb = .7;
    *distance = 120;
    *update = 10;
    *step = 2;
    *trip_max = 599;
    *scale_min = 3.;
    *range_min = 3.;
    *s2n_good = .9;
    *s2n_bad = .2;
    *ref_min = 10;
    *sec_range = 3.;
    *s2n_ref = 1.2;
    *range = .045;
    scale->xx = .055;
    scale->yy = .055;
    *angle = 0.;
    *ratio = .22;
    *ref_dev = 2.5;
    *bas_rat = .7;
    *bas_rat = .7;

    /* Open statement */
    fvar = fopen(var_path,"r");
    if (fvar == NULL) 
    {
        fprintf(stderr, "***error (readvar): "
                "cannot open '%s'\n", var_path);
        exit(1);
    }
    else 
        printf("\nreading input from \"%s\":\n", var_path);
     
    /* Read data */
    while ( (fgets(buf, STRSZ, fvar) != NULL) && (*buf != '.') ) 
    {
        if ( ispunct((unsigned char)buf[strspn(buf, " \t")]) )  continue;
        if ( sscanf(buf, "%2047s", var) != 1 ) continue;      /* empty line */
        buf[strcspn(buf, "\r\n")] = '\0';

        for ( i=0; i<VAR_MAX; i++)
            if ( ! strncasecmp( var, VAR[i], VAR_LEN ) ) break;

        switch (i+1) 
        {
            case  1 :  *cos_min = line_value(var_path, buf);	break;
            case  2 :  *cos_max = line_value(var_path, buf);	break;
            case  3 :  *verh = line_value(var_path, buf); break;
            case  4 :  *acci = line_value(var_path, buf); break;
            case  5 :  *accb = line_value(var_path, buf); break;
            case  6 :  *distance = line_integer(var_path, buf); break;
            case  7 :  *update = line_integer(var_path, buf); break;
            case  8 :  *step = line_integer(var_path, buf); break;
            case  9 :  *trip_max = line_integer(var_path, buf); break;
            case 10 :  *scale_min = line_value(var_path, buf); break;
            case 11 :  *range_min = line_value(var_path, buf); break;
            case 12 :  *s2n_good = line_value(var_path, buf); break;
            case 13 :  *s2n_bad = line_value(var_path, buf); break;
            case 14 :  *ref_min = line_integer(var_path, buf); break;
            case 15 :  *sec_range = line_value(var_path, buf); break;
            case 16 :  *s2n_ref = line_value(var_path, buf); break;
            case 17 :  *ref_dev = line_value(var_path, buf); break;
            case 18 :  *bas_rat = line_value(var_path, buf); break;
            case 19 :  *range = line_value(var_path, buf); break;
            case 20 :  scale->xx = line_value(var_path, buf); break;
            case 21 :  scale->yy = line_value(var_path, buf); break;
            case 22 :  *angle = line_value(var_path, buf); break;
            case 23 :  *ratio = line_value(var_path, buf); break;

            default :  mkiv_error("%s: wrong arguments in line '%s'", var_path, buf);
        }
    }
    fclose(fvar);

    /* Check the data */
    if (*step < 1 || *update < 1 || *trip_max < 1)
        mkiv_error("%s: STEP, UPDATE and TRIP_MAX must be at least 1", var_path);
    if (*verh <= 1.) mkiv_error("%s: VERH must be greater than 1", var_path);
    if (*sec_range <= 0. || scale->xx <= 0. || scale->yy <= 0.)
        mkiv_error("%s: SEC_RANGE, SCALE_A and SCALE_B must be greater than 0", var_path);
    if (*distance < 0 || *range < 0. || *range_min < 0. || *scale_min < 0. || *ratio < 0.)
        mkiv_error("%s: DISTANCE, RANGE, RANGE_MIN, SCALE_MIN and RATIO must not be negative", 
                   var_path);

    fparam = fopen(param_path,"a");
    if (fparam == NULL) 
    {
        fprintf(stderr, "***error (readvar): "
                "unable to open '%s'", param_path);
        exit(1);
    }
    else {
        VPRINT("writing input-values to '%s' \n\n", param_path);
        fprintf(fparam,"cos_min = %.2f \n",*cos_min);
        fprintf(fparam,"cos_max = %.2f \n",*cos_max);
        fprintf(fparam,"verh = %.2f \n",*verh);
        fprintf(fparam,"acci = %.2f \n",*acci);
        fprintf(fparam,"accb = %.2f \n",*accb);
        fprintf(fparam,"distance = %d \n",*distance);
        fprintf(fparam,"update = %d \n",*update);
        fprintf(fparam,"step = %d \n",*step);
        fprintf(fparam,"trip_max = %d \n",*trip_max);
        fprintf(fparam,"scale_min = %.1f \n",*scale_min);
        fprintf(fparam,"range_min = %.1f \n",*range_min);
        fprintf(fparam,"s2n_good = %.3f \n",*s2n_good);
        fprintf(fparam,"s2n_bad = %.3f \n",*s2n_bad);
        fprintf(fparam,"ref_min = %d \n",*ref_min);
        fprintf(fparam,"sec_range = %.1f \n",*sec_range);
        fprintf(fparam,"s2n_ref = %.2f \n",*s2n_ref);
        fprintf(fparam,"ref_dev = %.1f \n",*ref_dev);
        fprintf(fparam,"bas_rat = %.2f \n",*bas_rat);
        fprintf(fparam,"range = %.3f \n",*range);
        fprintf(fparam,"scale_a = %.3f \n",scale->xx);
        fprintf(fparam,"scale_b = %.3f \n",scale->yy);
        fprintf(fparam,"angle = %.1f \n",*angle);
        fprintf(fparam,"ratio = %.2f \n",*ratio);
        if (fclose(fparam) != 0) mkiv_error("cannot write '%s'", param_path);
        QQ {
            char *param_content = file_content(param_path); 
            if (param_content != NULL) printf("%s:\n%s\n", param_path, param_content);
            free(param_content);
        }
    }
    
    return 0;
}
/***************************************************************************/
