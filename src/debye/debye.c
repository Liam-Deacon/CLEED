/* 
 * File:   debye.c
 * Author: Liam Deacon 
 *
 * File contains: Method for calculating dr1 from Debye Temperature
 *
 * Created on 10 February 2012, 11:10
 */

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>  
#include <math.h> 
#include <string.h>

static int read_line(char *buffer, size_t buffer_size)
{
    if (buffer_size == 0) {
        return 0;
    }

    if (fgets(buffer, (int)buffer_size, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 1;
}

/* a number which is at least 0, or -1; one of the units can follow, e.g. " Da amu " */
static double read_number(const char *text, const char *units)
{
    char *end, unit[8] = " ";
    double value = strtod(text, &end);
    int complete;

    while (isspace((unsigned char)*end)) end++;
    complete = (*end == '\0');
    if (!complete && strlen(end) < sizeof(unit) - 2 && !strchr(end, ' ')) {
        strcat(unit, end);
        strcat(unit, " ");
        complete = (strstr(units, unit) != NULL);
    }
    return (end != text && complete && value >= 0.0 && isfinite(value)) ? value : -1.0;
}

/* constants */
#define H_BAR 1.05457148e-34
#define K_BOLTKZMANN 1.3806503e-23
#define H_BAR_SQ 1.1121210064293904e-68
#define KILOGRAMS_PER_AMU 1.66053886e-27
#define N_AVOGADRO 6.0221415e23 /* 6^23 atoms per mol */
#define KILOGRAMS_PER_ATOMIC_MASS 1/(N_AVOGADRO/1000)
#define N_STEPS 10000             /* for the integral */
/* strictly "(atomic mass)/(Avogadros number)" gives g, so divide be 1000 to get kg */

void usage(FILE *output, char *prog)
{
    fprintf(output, "Usage: %s \n\nOPTIONS:-\n", prog);
    fprintf(output, "-T <expt_temperature>\n");
    fprintf(output, "\tspecify the absolute temperature of the experiment in Kelvin.\n");
    fprintf(output, "\tnote: default is 293K if no value given\n");
    fprintf(output, "-D <Debye Temperature (K)>\n");
    fprintf(output, "-M <mass> [optional: --kg]\n");
    fprintf(output, "\t<mass> is the mass in amu(Da) %s", 
                    "or kilograms(kg) if --kg flag used\n");
    fprintf(output, "-o <output_file>\n");
    fprintf(output, "-h --help\n\tprint this help\n");
    fprintf(output, "-v --verbose\n");
    fprintf(output, "\tprint verbose output");
 
}

int main(int argc, char *argv[]) {
  /* Set variables */
  int i;
  int kilo_flag, verbose_flag;
  const char *mass_units;
  
  double temp, amu, mass, debye_temp, integral = 0.0;
  long double displacement, rms_displacement, dr1;

  char line[1024];
  const char *temp_str = "", *debye_str = "", *amu_str = "", *out_str = ""; /* options */
  
  /* initialise variables */
  temp = amu = mass = debye_temp = displacement = rms_displacement = dr1 = 0.0;
  kilo_flag = verbose_flag = 0;
  
	  for (i = 1; i < argc; i++) { 
  
    if (i + 1 != argc + 1) {
	  
	  if (i + 1 == argc && (!strcmp(argv[i],"-T") || !strcmp(argv[i],"-D") ||
	                        !strcmp(argv[i],"-M") || !strcmp(argv[i],"-o"))) {
	    fprintf(stderr, "*** error (debye): option %s needs a value\n", argv[i]);
        return 1;
	  }
	  
	  if (strcmp(argv[i],"-T") == 0) {
	    temp_str = argv[i+1];
        i++;
        continue;
	  }
	  
	  if (strcmp(argv[i],"-D") == 0) {
	    debye_str = argv[i+1];
        i++;
        continue;
	  }
	  
	  if (strcmp(argv[i],"-M") == 0) {
	    amu_str = argv[i+1];
        i++;
        continue;
	  }
	  
	  if (strcmp(argv[i],"--kg") == 0) {
        kilo_flag = 1;
	  }
	    
	  if (strcmp(argv[i],"-o") == 0) {
	    out_str = argv[i+1];
        i++;
        continue;
	  }
	  
	  if (strcmp(argv[i],"-h") == 0 || strcmp(argv[i],"--help") == 0) {
	    usage(stdout, argv[0]);
        return 0;
	  }
      
      if (strcmp(argv[i],"-v") == 0 || strcmp(argv[i],"--verbose") == 0) {
        verbose_flag = 1;
      }
    }
  }
  
  /* the last value counts if an option is given twice; missing values are asked for */
  mass_units = kilo_flag ? " kg " : " Da amu u ";
  temp = read_number(temp_str, " K ");
  debye_temp = read_number(debye_str, " K ");
  amu = read_number(amu_str, mass_units);
  if (*temp_str && temp < 0.0) {
    fprintf(stderr, "*** error (debye): wrong temperature '%s'\n", temp_str);
    return 1;
  }
  if (*debye_str && debye_temp <= 0.0) {
    fprintf(stderr, "*** error (debye): wrong Debye temperature '%s'\n", debye_str);
    return 1;
  }
  if (*amu_str && amu <= 0.0) {
    fprintf(stderr, "*** error (debye): wrong mass '%s' (amu, or kg with --kg)\n", amu_str);
    return 1;
  }
  if (!*temp_str && debye_temp > 0.0 && amu > 0.0)
    temp = 293.0;
  
  if (verbose_flag) {
    printf("Debye Temperature Calculator\n");
    printf("============================\n");
  }
  
  /* Do checks & get input if needed
     Incorrect input returns -1.0 from read_number */
  while (amu <= 0.0) {
    if ( !kilo_flag ) {
        printf("Input mass of atom in atomic mass units: ");
    } 
    else {
        printf("Input mass of atom in kilograms: ");  
    }
	    if (!read_line(line, sizeof(line))) {
	      fprintf(stderr, "Failed to read input.\n");
	      return 1;
	    }
	    amu = read_number(line, mass_units); 
	  }
  
  if (!kilo_flag) {
    mass = amu*KILOGRAMS_PER_AMU; 
  } 
  else {
    mass = amu; 
  }
  
  /* get experimental temperature */
	  while (temp < 0.0) {
	    printf("Input experimental temperature (K): ");
	    if (!read_line(line, sizeof(line))) {
	      fprintf(stderr, "Failed to read input.\n");
	      return 1;
	    }
	    temp = read_number(line, " K ");
	  } 

  /* get Debye temperature */
	  while (debye_temp <= 0.0) {
	    printf("Input Debye Temperature (K): ");
	    if (!read_line(line, sizeof(line))) {
	      fprintf(stderr, "Failed to read input.\n");
	      return 1;
	    }
	    debye_temp = read_number(line, " K "); 
	  } 
  
  /* Calculate mean square displacement of atomic vibrations in the Debye model:
       <r^2> = <x^2> + <y^2> + <z^2>
             = 9 hbar^2 / (m kB T_D) * (1/4 + (T/T_D)^2 * Integral x/(exp(x) - 1) dx),
     x from 0 to T_D/T; 1/4 is the motion which remains at T = 0. This is the radial displacement which dr1 expects. */
  if (temp > 0.0) {
    double limit = debye_temp/temp;
    double step = (limit < 40.0 ? limit : 40.0)/N_STEPS;   /* for x > 40, nothing is added */
    for (i = 0; i < N_STEPS; i++)
      integral += (i + 0.5)*step/expm1(step*(i + 0.5));
    integral *= step*(temp/debye_temp);
    integral *= temp/debye_temp;
  }
  displacement = (H_BAR/K_BOLTKZMANN)*H_BAR;
  
  /* Note this is done in 2 parts to reduce rounding errors due to sig. figs. */
  displacement *= 9.0/(mass*debye_temp)*(0.25 + integral);
  
  /* Calculate final rms displacement */
  rms_displacement = sqrt(displacement);
  dr1 = rms_displacement*1e+10;
  if (!isfinite((double)dr1)) {
    fprintf(stderr, "*** error (debye): no result for these values\n");
    return 1;
  }
  
  /* write output */
  if (strcmp(out_str, "") != 0 ) {
    FILE *fo;
    fo = fopen(out_str, "w");
    if (fo == NULL) {
      fprintf(stderr, "Cannot open output file: '%s'\n", out_str);
      exit(1);
    }
    
    /* write output to file */
    fprintf(fo, "Mass (amu) = %f\n", mass/KILOGRAMS_PER_AMU);
    fprintf(fo, "Expt._Temp. (K): %f\n", (double)temp); 
    fprintf(fo, "Debye_Temp. (K): %f\n", (double)debye_temp);
    fprintf(fo, "<u>^2 (sq. m): %g\n", (double)displacement);
    fprintf(fo, "dr1 (1e-10 m): %f\n", (double)dr1); 
    
    i = ferror(fo);
    if (fclose(fo) != 0 || i != 0) {
      fprintf(stderr, "*** error (debye): could not write the file '%s' completely\n", out_str);
      return 1;
    }
  }
  
  if (verbose_flag) {
    printf("Mass: %g kg\n", (double)mass);
    printf("Expt._Temp.: %f K\n", (double)temp); 
    printf("Debye_Temp.: %f K\n", (double)debye_temp);
    printf("Mean square displacement: %g m^2\n", (double)displacement);
    printf("dr1: %f Angstroms\n", (double)dr1);
  }
  else {
    printf("%f\n", (double)dr1);
  }
  if (fflush(stdout) != 0 || ferror(stdout)) {
    fprintf(stderr, "*** error (debye): could not write the output\n");
    return 1;
  }
  return 0;
}
