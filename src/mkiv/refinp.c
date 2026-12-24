
/**************************************************************************<
    >
    >         File Name: refinp.c
    >
>**************************************************************************/

#include "mkiv.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

int ref_inp(int *naux, struct spot *aux, int verb, const char *pos_path)

/***************************************************************************
  SU/ 17.04.91
  GH/ 05.08.92
  CS/11.8.93    

 Purpose:
  ref_inp reads the indices and positions of (at least 3) reflexes from
  the standard input

 Input:
  int verb - defines amount of output.
  pos_path - position file: former spots are read from it, new ones are 
             written to it.

 Output:
  int *naux - number of spots
  struct spot *aux - indices and positions of spots

***************************************************************************/

{
    int i;
    char line_buffer[STRSZ];
    FILE *in_out;

/**************************************************************************/

    fprintf(stdout,"Enter number of spots for determination of basis (at least 3):\n");
    fprintf(stdout,"\t<num>:\tinput through terminal\n");
    fprintf(stdout,"\tr:\tformer input will be read \n\t\tfrom file '%s'\n", pos_path);
    /* skip empty lines, such as the end of the last line of a former input */
    do {
        if (fgets(line_buffer, STRSZ, stdin) == NULL) {
            if (!(verb&QUICK)) ERR_EXIT(mkiv : number of reference spots expected)
            *line_buffer = '\0';
        }
    } while ( !(verb&QUICK) && line_buffer[strspn(line_buffer, " \t\r\n")] == '\0' );
    *naux = 0;

    if ( verb&QUICK || ( !(verb&QUICK) && *line_buffer=='r' ) ) {
        if ((in_out = fopen(pos_path, "r")) == NULL)
            mkiv_error("cannot read the reference spots from '%s'", pos_path);
        fprintf(stdout, "Reading reference spot positions from '%s' \n", pos_path);

        if (fscanf(in_out, "%d", naux) != 1)
            mkiv_error("%s: number of reference spots expected", pos_path);
        if (*naux > REF_MAX) mkiv_error("%s: too many reference spots", pos_path);
        if (*naux < 3) mkiv_error("%s: at least 3 reference spots are necessary", pos_path);
        QQ printf("\t%3d reflexes:\n",*naux);
        for (i=0; i<*naux; i++) {
            if (fscanf(in_out, "%f %f",&(aux[i].lind1),&(aux[i].lind2) ) != 2 ||
                fscanf(in_out, "%f %f",&(aux[i].xx),&(aux[i].yy) ) != 2)
                mkiv_error("%s: reference spots are missing", pos_path);
            QQ printf("\t(%4.2f,%4.2f) at\t(%3.0f,%3.0f)\n",
                     aux[i].lind1,aux[i].lind2, aux[i].xx,aux[i].yy );
        }
        fclose(in_out);
    }
    else {
        sscanf(line_buffer,"%d", naux);
        if (*naux > REF_MAX) mkiv_error("too many reference spots");
        for (i=0; i<*naux; i++) {
            fprintf(stdout," Enter indices for one reflex:\n");
            if (scanf("%f%f",&(aux[i].lind1),&(aux[i].lind2) ) != 2)
                mkiv_error("indices of a reference spot expected");
            fprintf(stdout," Enter horizontal and vertical comp. of reflex position;\n");
            if (scanf("%f%f",&(aux[i].xx),&(aux[i].yy) ) != 2)
                mkiv_error("position of a reference spot expected");
        }
        if (*naux < 3) return 0;       /* the main program asks again */

        /* keep the spots for the next run */
        use_file(pos_path, "position file", 1);
        file_backup(pos_path);
        if ((in_out = fopen(pos_path, "w")) == NULL)
            mkiv_error("cannot write '%s'", pos_path);
        fprintf(in_out, "%d\n", *naux);
        for (i=0; i<*naux; i++)
            fprintf(in_out, "%f %f\n%f %f\n",
                    aux[i].lind1, aux[i].lind2, aux[i].xx, aux[i].yy);
        if (fclose(in_out) != 0) mkiv_error("cannot write '%s'", pos_path);
    }
    
    return 0;
}
/***************************************************************************/
