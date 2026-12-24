/****************************************************************************
                        LATT.C (Georg Held 01.05.06)

CHANGES

 15.04.2006 - Creation
 27.04.2006 - include hcp, bcc, dia.
 29.04.2006 - correct format of *.xyz file 
            - allow input from file (CLEED format).
 01.05.2006 - calculate indices for lattice vectors.
 20.05.2013 - [LD] added script on line 2 of output
            - [LD] max displacement options
 02.06.2013 - [LD] --version option added
 29.04.2014 - [LD] Moved preprocessor information into header "latt.h"
 
Format of output file will be XYZ:
     <number of atoms>
     # [<script> #] (<h>;<k>;<l>)
     <element>  <x> <y> <z>
     ...

****************************************************************************/

#include "latt.h"
#include "miller_index.h"
#include <sys/stat.h>

FILE *ctr_stream;

#ifdef _WIN32
#define NULL_DEVICE "NUL"
#else
#define NULL_DEVICE "/dev/null"
#endif
FILE *inf_stream;

#define EPSILON 1e-6    /* rounding errors */
#define CELLS_MAX 1e9   /* number of cells times number of atoms in the cell */

/* Are both names the same existing file? Other spellings and links count, too. */
static int same_file(const char *a, const char *b)
{
#ifdef _WIN32
  char full_a[_MAX_PATH], full_b[_MAX_PATH];
  return _fullpath(full_a, a, _MAX_PATH) != NULL && _fullpath(full_b, b, _MAX_PATH) != NULL &&
         _stricmp(full_a, full_b) == 0;
#else
  struct stat file_a, file_b;
  return stat(a, &file_a) == 0 && stat(b, &file_b) == 0 && S_ISREG(file_a.st_mode) &&
         file_a.st_dev == file_b.st_dev && file_a.st_ino == file_b.st_ino;
#endif
}

static int in_image(double x, double y, double image_len, double tolerance)
{
  return (x >= -tolerance) && (x < image_len - tolerance) &&
         (y >= -tolerance) && (y < image_len - tolerance);
}

/*
  Find the unit cell of the surface perpendicular to z:
  b1, b2: shortest independent lattice vectors parallel to the surface,
  b3:     shortest lattice vector to the next lattice plane below.
  ind:    indices with respect to a1, a2, a3.

  Return value: 0, or 1 if one of the vectors is longer than max_len.
*/
static int find_unit_cell(const lattice_t *lat, const coord_t *a1, const coord_t *a2,
                          const coord_t *a3, double max_len,
                          coord_t *b1, coord_t *b2, coord_t *b3, int ind[3][3])
{
  coord_t a[3], *b[3];
  long long planes[3], n[3][3];
  int i, too_long = 0;

  a[0] = *a1;
  a[1] = *a2;
  a[2] = *a3;
  b[0] = b1;
  b[1] = b2;
  b[2] = b3;

  lattice_get_planes(lat, planes);
  if (lattice_surface_cell(a, planes, n) != 0) return 1;

  for (i = 0; i < 3; i ++)
  {
    coord_set(b[i], n[i][0] * a1->x + n[i][1] * a2->x + n[i][2] * a3->x,
                    n[i][0] * a1->y + n[i][1] * a2->y + n[i][2] * a3->y,
                    n[i][0] * a1->z + n[i][1] * a2->z + n[i][2] * a3->z);
    ind[i][0] = (int)n[i][0];
    ind[i][1] = (int)n[i][1];
    ind[i][2] = (int)n[i][2];
    if (coord_get_magnitude(b[i]) >= max_len) too_long = 1;
  }
  return too_long;
}

int main(int argc, char *argv[])
{

  char line_buffer[STRSZ];
  
  int n1, n2, n3;
  
  size_t n_bas = 0;
  size_t i_bas;
  size_t i_atom, j_atom;
  
  double faux_x, faux_y, faux_z;
  
  char *bas_name = (char *)malloc(sizeof(char) * NAMSZ);
  
  double nor_len = 0.0;
  
  int ind[3][3] = { {0, 0}, {0, 0}, {0, 0} };
  miller_hkl_t miller;
  
  /* variables for print out */
  double dist_min, dist_max;
  
  int n_atoms;
  int n1_max, n2_max, n3_min, n3_max;
  double layer_x, layer_y, z_min, max_len;
  double tol_xy, tol_z;     /* two positions are the same */
  int i_pass;
  
  FILE *out_stream;
  
  lattice_t *lat = lattice_init(1);
  
  /********************************************************
   * Preset input / output streams
   ********************************************************/
  
  out_stream = stdout;
  ctr_stream = stdout;
  inf_stream = stderr;
   
  nor_len = 0.0;

  /********************************************************
   * Check command line and decode arguments
   ********************************************************/

  #if DEBUG > 0
  fprintf(stderr, "#LATT debug info\n");
  fprintf(stderr, "#TOLERANCE = %7.4f\n", TOLERANCE);
  #endif  
  
  latt_parse_args(argc, argv, lat);

  if (strcmp(lat->input_filename, "stdin") == 0 || strlen(lat->output_filename) == 0)
  {
    /* only the atoms on stdout: the control output is on stderr */
    if ((ctr_stream = fopen(NULL_DEVICE, "w")) == NULL) ctr_stream = stderr;
  } 

  if (strlen(lat->output_filename) > 0)
  {  
    if (snprintf(line_buffer, STRSZ, "%s.inf", lat->output_filename) >= STRSZ)
    {
      fprintf(stderr, "*** error (latt): "
            "output file name too long %s\n", lat->output_filename);
      exit(1);
    }
    if (same_file(lat->output_filename, lat->input_filename) || same_file(line_buffer, lat->input_filename))
    {
      fprintf(stderr, "*** error (latt): %s cannot be input and output\n", lat->input_filename);
      exit(1);
    }
    if ((inf_stream = fopen(line_buffer, "w")) == NULL)
    {
    fprintf(stderr, "*** error: "
            "open failed %s\n", line_buffer);
    exit(1);
    }
  }
   
  fprintf(inf_stream, "# LATT: version %s\n", PROG_VERSION);
  fprintf(ctr_stream, "# LATT: version %s\n", PROG_VERSION);
   
  if (strcmp(lat->input_filename, "stdin") != 0)
  {
    fprintf(inf_stream, " %s (%.0f;%.0f;%.0f)\n", lat->atoms[0].element, 
            lat->vec_h, lat->vec_k, lat->vec_l);
    fprintf(ctr_stream, " %s (%.0f;%.0f;%.0f)\n", lat->atoms[0].element, 
            lat->vec_h, lat->vec_k, lat->vec_l);

    switch(lat->latt_type)
    {
      case LAT_FCC: 
        sprintf(line_buffer, " lattice: FCC ");
        break;
      case LAT_HCP: 
        sprintf(line_buffer, " lattice: HCP ");
        break;
      case LAT_BCC:
        sprintf(line_buffer, " lattice: BCC ");
        break;
      case LAT_DIA: 
        sprintf(line_buffer, " lattice: DIA ");
        break;
      default:
        sprintf(line_buffer, " lattice: *** ");
    }
    
    fprintf(inf_stream, " %s a_latt = %7.3f, c_latt = %7.3f\n", 
            line_buffer, lat->a_latt, lat->c_latt);
    fprintf(ctr_stream, " %s a_latt = %7.3f, c_latt = %7.3f\n", 
            line_buffer, lat->a_latt, lat->c_latt);
  }
  else 
  {
    /*! TODO */
  }
 
/***********************************************************
    BEGIN CALCULATIONS
************************************************************/
  coord_t *a1 = coord_init();
  coord_t *a2 = coord_init();
  coord_t *a3 = coord_init();  
  coord_t *nor = coord_init();
  coord_t *bas = coord_init();
  
  basis_t *a = basis_init();
  
  if (lattice_setup(lat, a1, a2, a3, nor, &bas, &bas_name, &n_bas) != 0)
  {
    fprintf(stderr, "*** error (latt): failed to set up lattice basis\n");
    return 1;
  }
  
  nor_len = coord_get_magnitude(nor);
  basis_set_a1(a, a1);
  basis_set_a2(a, a2);
  basis_set_a3(a, a3);
  
/********************************************************
 Control output
********************************************************/
  fprintf(inf_stream, "\n Before rotation:\n" );
  basis_printf(inf_stream, a);
  fprintf(inf_stream, "normal: ");
  coord_printf(inf_stream, nor);
  fprintf(inf_stream, "|normal| = %7.3f \n", nor_len );
  fprintf(inf_stream, " Basis:\n" );
  
  fprintf(ctr_stream, "\n Before rotation:\n" );
  basis_printf(ctr_stream, a);
  fprintf(ctr_stream, "normal: ");
  coord_printf(ctr_stream, nor);
  fprintf(ctr_stream, "|normal| = %7.3f \n", nor_len );
  fprintf(ctr_stream, " Basis:\n" );

  for(i_bas = 0; i_bas < n_bas; i_bas ++)
  {
    fprintf(inf_stream, "\tbas[%zu] = %s (%7.3f; %7.3f; %7.3f)\n", 
            i_bas, bas_name+(i_bas*NAMSZ), 
            bas[i_bas].x, bas[i_bas].y, bas[i_bas].z);
    fprintf(ctr_stream, "\tbas[%zu] = %s (%7.3f; %7.3f; %7.3f)\n", 
            i_bas, bas_name+(i_bas*NAMSZ), 
            bas[i_bas].x, bas[i_bas].y, bas[i_bas].z);
  }
  
  
/********************************************************
 Calculate Rotation matrix
********************************************************/
 double **R = normal_get_rotation_matrix(nor);


  #if DEBUG == 1
  fprintf(stderr, "#rotation matrix: \n"
          "#  %9.4f %9.4f %9.4f\n"
          "#  %9.4f %9.4f %9.4f\n"
          "#  %9.4f %9.4f %9.4f\n", 
          R[0][0], R[0][1], R[0][2], 
          R[1][0], R[1][1], R[1][2], 
          R[2][0], R[2][1], R[2][2]);
  #endif

/********************************************************
 Rotate lattice vectors and basis vectors
********************************************************/

  basis_t *rot_a = basis_rotate_basis(a, R);
  coord_t *rot_nor = basis_rotate_normal(nor, R);

  coord_t *rot_bas = basis_rotate_vector_list(bas, n_bas, R);
  
  coord_t *b1 = coord_init();
  coord_t *b2 = coord_init();
  coord_t *b3 = coord_init();

  fprintf(ctr_stream, "\n First rotation:\n" );
  basis_printf(ctr_stream, rot_a);
  fprintf(ctr_stream, "normal: ");
  coord_printf(ctr_stream, rot_nor);
  fprintf(ctr_stream, "|normal| = %7.3f \n", coord_get_magnitude(rot_nor));
  
  basis_copy(a, rot_a);
  basis_get_vectors(a, a1, a2, a3);
  for (i_bas = 0; i_bas < n_bas; i_bas ++) 
  {
    coord_copy(&bas[i_bas], &rot_bas[i_bas]); 
  }

/********************************************************
 Find lattice vectors b1, b2, b3
********************************************************/

/* the longest vector to be tried is at least as long as the input vectors */
  max_len = fmax(lat->max_disp, lat->max_disp_z);
  max_len = fmax(max_len * lat->a_nn, fmax(coord_get_magnitude(a1),
                 fmax(coord_get_magnitude(a2), coord_get_magnitude(a3)))) + TOLERANCE;

  if (find_unit_cell(lat, a1, a2, a3, max_len, b1, b2, b3, ind) != 0)
  {
    fprintf(stderr, "*** error (latt): no unit cell found for the surface "
            "(%g;%g;%g), try a larger displacement (-d)\n",
            lat->vec_h, lat->vec_k, lat->vec_l);
    exit(1);
  }

  coord_t *faux = coord_init();

  fprintf(ctr_stream, "\n interm vectors (1):\n");
  
  basis_t *b = basis_init_vectors(b1, b2, b3);
  
  basis_printf(ctr_stream, b);

/********************************************************
 rotate lattice vectors b1, b2, b3 such that b1 || x-axis
 make sure, b1 / b2 is a right-handed system 
 make sure, < b1,b2 is  greater than 90deg 
********************************************************/
  basis_t *rot_b = basis_rotate_parallel_to_x_axis_rhs(b, R);
  basis_free(b);
  b = rot_b;
  basis_get_vectors(b, b1, b2, b3);

  for(i_bas = 0; i_bas < n_bas; i_bas ++)
  {
    faux_x = bas[i_bas].x; 
    faux_y = bas[i_bas].y; 

    bas[i_bas].x = (R[0][0] * faux_x) + (R[0][1] * faux_y);
    bas[i_bas].y = (R[1][0] * faux_x) + (R[1][1] * faux_y);
  }

  fprintf(ctr_stream, "\n interm vectors (2):\n");
  basis_printf(ctr_stream, b);

/********************************************************
 Make sure, b1 / b2 is a right-handed system:
 b2->y must be positive, if not, replace b2 by -b2.
********************************************************/

  if( b2->y < 0. )
  {
    b2->x *= -1;
    b2->y *= -1;

    ind[1][0] *= -1;
    ind[1][1] *= -1;
    ind[1][2] *= -1;
  }

/********************************************************
 Make sure, < b1,b2 is  greater than 90deg
 cos must be <= 0, if not, replace b2 by b2-b1.
 A right angle may be a little smaller, because the numbers in a file are
 rounded. The limit is an angle, so it is the same for small and large cells.
********************************************************/

  if( (b1->x*b2->x + b1->y*b2->y) >
      LATT_ANGLE_TOLERANCE * hypot(b1->x, b1->y) * hypot(b2->x, b2->y) )
  {
    b2->x -= b1->x;
    b2->y -= b1->y;

    ind[1][0] -= ind[0][0];
    ind[1][1] -= ind[0][1];
    ind[1][2] -= ind[0][2];
  }

/********************************************************
 Indices for fcc and bcc:
********************************************************/

  if (lat->latt_type == LAT_FCC)
  {
    miller.h = (ind[0][0] + ind[0][1]);
    miller.k = (ind[0][1] + ind[0][2]);
    miller.l = (ind[0][0] + ind[0][2]);
    
    ind[0][0] = miller.h; 
    ind[0][1] = miller.k; 
    ind[0][2] = miller.l;

    miller.h = (ind[1][0] + ind[1][1]);
    miller.k = (ind[1][1] + ind[1][2]);
    miller.l = (ind[1][0] + ind[1][2]);
    
    ind[1][0] = miller.h; 
    ind[1][1] = miller.k; 
    ind[1][2] = miller.l;

    miller.h = (ind[2][0] + ind[2][1]);
    miller.k = (ind[2][1] + ind[2][2]);
    miller.l = (ind[2][0] + ind[2][2]);
    
    ind[2][0] = miller.h; 
    ind[2][1] = miller.k; 
    ind[2][2] = miller.l;
  }

  if (lat->latt_type == LAT_BCC)
  {
    miller.h = (2*ind[0][0] + ind[0][2]);
    miller.k = (2*ind[0][1] + ind[0][2]);
    miller.l = (ind[0][2]);
    
    ind[0][0] = miller.h; 
    ind[0][1] = miller.k; 
    ind[0][2] = miller.l;

    miller.h = (2*ind[1][0] + ind[1][2]);
    miller.k = (2*ind[1][1] + ind[1][2]);
    miller.l = (ind[1][2]);
    
    ind[1][0] = miller.h; 
    ind[1][1] = miller.k; 
    ind[1][2] = miller.l;

    miller.h = (2*ind[2][0] + ind[2][2]);
    miller.k = (2*ind[2][1] + ind[2][2]);
    miller.l = (ind[2][2]);
    
    ind[2][0] = miller.h; 
    ind[2][1] = miller.k; 
    ind[2][2] = miller.l;
  }
  

  fprintf(inf_stream, "\n Final vectors:\n");
  fprintf(inf_stream, " b1 = (%7.3f; %7.3f; %7.3f): [%d; %d; %d]\n", 
                      b1->x, b1->y, b1->z, ind[0][0], ind[0][1], ind[0][2]);
  fprintf(inf_stream, " b2 = (%7.3f; %7.3f; %7.3f): [%d; %d; %d]\n", 
                      b2->x, b2->y, b2->z, ind[1][0], ind[1][1], ind[1][2]);
  fprintf(inf_stream, " b3 = (%7.3f; %7.3f; %7.3f): [%d; %d; %d]\n", 
                      b3->x, b3->y, b3->z, ind[2][0], ind[2][1], ind[2][2]);
  fprintf(inf_stream, " Basis:\n" );
  
  fprintf(ctr_stream, "\n Final vectors:\n");
  fprintf(ctr_stream, " b1 = (%7.3f; %7.3f; %7.3f): [%d; %d; %d]\n", 
                      b1->x, b1->y, b1->z, ind[0][0], ind[0][1], ind[0][2]);
  fprintf(ctr_stream, " b2 = (%7.3f; %7.3f; %7.3f): [%d; %d; %d]\n", 
                      b2->x, b2->y, b2->z, ind[1][0], ind[1][1], ind[1][2]);
  fprintf(ctr_stream, " b3 = (%7.3f; %7.3f; %7.3f): [%d; %d; %d]\n", 
                      b3->x, b3->y, b3->z, ind[2][0], ind[2][1], ind[2][2]);
  
  fprintf(ctr_stream, " Basis:\n" );
  for(i_bas = 0; i_bas < n_bas; i_bas ++)
  {
    fprintf(inf_stream, "\tbas[%zu] = %s (%7.3f; %7.3f; %7.3f)\n", 
            i_bas, bas_name+(i_bas*NAMSZ), 
            bas[i_bas].x, bas[i_bas].y, bas[i_bas].z);
    fprintf(ctr_stream, "\tbas[%zu] = %s (%7.3f; %7.3f; %7.3f)\n", 
            i_bas, bas_name+(i_bas*NAMSZ), 
            bas[i_bas].x, bas[i_bas].y, bas[i_bas].z);
  }

/* area of unit cell */
  faux->x = fabs(b1->x*b2->y - b2->x*b1->y);

/* volume of unit cell */
  faux->y = fabs(-faux->x * b3->z);
  fprintf(inf_stream, "\n area = %7.3f; volume = %7.3f\n", faux->x, faux->y);
  fprintf(ctr_stream, "\n area = %7.3f; volume = %7.3f\n", faux->x, faux->y);

/********************************************************
 Create list of atoms
 i_pass = 0: find number of atoms in list (n_atoms).
 i_pass = 1: write atoms to list.
********************************************************/

/* n_atom will be changed later */
  n_atoms = lat->n_atoms;
  
/* cycle through layers */
  if (lat->max_layers == 0) 
  {
    lat->max_layers = (int)( rint (-3. * lat->a_nn / (b3->z) ) );
  }

/*
 Range of layers and cells. If only atoms within the limits are used, the
 sample is max_layers * |b3_z| deep and the cells must cover the image.
 More cells than those which cover the image are never needed.
*/
  double low = 0., high = 0., lateral = 0., cells_1, cells_2;
  if (lat->max_cells == 0)
  {
    for(i_bas = 0; i_bas < n_bas; i_bas ++)
    {
      low = fmin(low, bas[i_bas].z);
      high = fmax(high, bas[i_bas].z);
      lateral = fmax(lateral, fmax(fabs(bas[i_bas].x), fabs(bas[i_bas].y)));
    }
  }
  cells_2 = ceil((lat->image_len + lateral) / b2->y) + 2.;
  cells_1 = ceil((lat->image_len + lateral + cells_2 * fabs(b2->x)) / b1->x) + 2.;
  if (lat->max_cells > 0)
  {
    cells_1 = fmin(cells_1, (double)lat->max_cells);
    cells_2 = fmin(cells_2, (double)lat->max_cells);
  }
  if ( !((lat->max_layers + (high - low) / fabs(b3->z) + 3.) * cells_1 * cells_2 * n_bas < CELLS_MAX) )
  {
    fprintf(stderr, "*** error (latt): too many atoms, use a smaller number of layers "
            "(--max-layers, nl:) or a shorter image (il:)\n");
    exit(1);
  }
  n1_max = (int)cells_1;
  n2_max = (int)cells_2;
  n3_min = 0;
  n3_max = (int)lat->max_layers;
  if (lat->max_cells == 0)
  {
    n3_min = (int)floor(-low / b3->z) - 1;
    n3_max += (int)ceil(-high / b3->z) + 1;
  }
  /* less than the distance of the atoms or planes, also for very small cells */
  tol_xy = fmin(TOLERANCE, 0.01 * b1->x);
  tol_z = fmin(TOLERANCE, 0.25 * fabs(b3->z));
  z_min = lat->max_layers * b3->z + tol_z;

  for(i_pass = 0; i_pass < 2; i_pass ++)
  {
    i_atom = 0;

    if(i_pass > 0) 
    {
      if( (n_atoms < 1) ||
          ((lat->max_atoms > 0) && ((size_t)n_atoms > lat->max_atoms)) )
      {
        fprintf(stderr, "*** error (latt): %d atoms (maximum: %zu)\n",
                n_atoms, lat->max_atoms);
        exit(1);
      }
      if(lattice_realloc(lat, n_atoms) != LATTICE_OPERATION_SUCCESS)
      {
        fprintf(stderr, "*** error (latt): could not allocate %d atoms\n", n_atoms);
        exit(1);
      }
      lat->n_atoms = n_atoms;
      for(i_bas = 0; i_bas < lat->n_atoms; i_bas ++)
      {
        free(lat->atoms[i_bas].element);
        lat->atoms[i_bas].element = (char *) calloc(NAMSZ, sizeof(char));
        if(lat->atoms[i_bas].element == NULL)
        {
          fprintf(stderr, "*** error (latt): could not allocate %d atoms\n", n_atoms);
          exit(1);
        }
      }
      fprintf(ctr_stream, " n_atom = %zu; n_layers = %zu\n",
              lat->n_atoms, lat->max_layers);
    }


    for(n3 = n3_min; n3 < n3_max; n3 ++)
    {
      /* origin of the layer, shifted into the unit cell at the surface */
      n2 = (int)floor(n3 * b3->y / b2->y + EPSILON);
      n1 = (int)floor((n3 * b3->x - n2 * b2->x) / b1->x + EPSILON);
      layer_x = n3 * b3->x - n1 * b1->x - n2 * b2->x;
      layer_y = n3 * b3->y - n2 * b2->y;

      for(n1 = -n1_max; n1 < n1_max; n1 ++)
      {
        for(n2 = -n2_max; n2 < n2_max; n2 ++)
        {
          faux->x = n1 * b1->x + n2 * b2->x + layer_x;
          faux->y = n2 * b2->y + layer_y;
          faux->z = n3 * b3->z;

          /* complete unit cells if max_cells > 0 */
          if( (lat->max_cells > 0) && !in_image(faux->x, faux->y, lat->image_len, tol_xy) )
            continue;

          for(i_bas = 0; i_bas < n_bas; i_bas ++)
          {
            faux_x = faux->x + bas[i_bas].x;
            faux_y = faux->y + bas[i_bas].y;
            faux_z = faux->z + bas[i_bas].z;

            /* otherwise only atoms within the limits */
            if( (lat->max_cells == 0) &&
                ( !in_image(faux_x, faux_y, lat->image_len, tol_xy) ||
                  (faux_z > tol_z) || (faux_z < z_min) ) )
              continue;

            if(i_pass > 0)
            {
              lat->atoms[i_atom].x = faux_x;
              lat->atoms[i_atom].y = faux_y;
              lat->atoms[i_atom].z = faux_z;
              snprintf(lat->atoms[i_atom].element, NAMSZ, "%s",
                       bas_name + (i_bas * NAMSZ));
            }
            i_atom ++;
          }  /* for i_bas */
        }
      }  /* for n1, n2 */
    }  /* for n3 */

    n_atoms = i_atom;

  } /* i_pass */

/********************************************************
 Sort list of atoms
 Find shortest / longest inter-layer distance
********************************************************/

  for(i_atom = 0; i_atom < lat->n_atoms; i_atom ++)
  {
    for(j_atom = i_atom+1; j_atom < lat->n_atoms; j_atom ++)
    {
      if(lat->atoms[j_atom].z > lat->atoms[i_atom].z + tol_z)
      {
        lattice_atom_index_swap(lat, i_atom, j_atom);
      }
    } /* for j_atoms */
  } /* for i_atoms */

  dist_min = dist_max = 0.;             /* no distance yet */
  for(i_atom = 1; i_atom < lat->n_atoms; i_atom ++)
  {
    faux_z = lat->atoms[i_atom-1].z - lat->atoms[i_atom].z;
    if( faux_z <= tol_z ) continue;
    if( (dist_min == 0.) || (faux_z < dist_min) ) dist_min = faux_z;
    if( faux_z > dist_max ) dist_max = faux_z;
  }

  if (dist_max > 0.)
  {
    fprintf(ctr_stream, " dist_min/dist_max = %.3f /%.3f \n", dist_min, dist_max);
    fprintf(inf_stream, " shortest/longest layer distance = %.3f /%.3f \n",
            dist_min, dist_max);
  }
  else
  {
    fprintf(ctr_stream, " all atoms are in one layer\n");
    fprintf(inf_stream, " all atoms are in one layer\n");
  }

  /* opened here, so that an old file is not lost if the input is wrong */
  if (strlen(lat->output_filename) > 0 && (out_stream = fopen(lat->output_filename, "w")) == NULL)
  {
    fprintf(stderr, "*** error: open failed %s\n", lat->output_filename);
    exit(1);
  }
  lattice_printf(out_stream, lat);
  fprintf(inf_stream, "\n Atoms in list = %d; layers = %zu\n", n_atoms, lat->max_layers);
  
  /* a full disk is noticed here at the latest */
  i_atom = ferror(inf_stream) || ferror(out_stream);
  if (inf_stream != stderr && fclose(inf_stream) != 0) i_atom = 1;
  if (fclose(out_stream) != 0) i_atom = 1;
  fclose(ctr_stream);
  if (i_atom != 0)
  {
    fprintf(stderr, "*** error (latt): could not write the output\n");
    exit(1);
  }

  /* clean up */
  coord_free(a1);
  coord_free(a2);
  coord_free(a3);
  coord_free(nor);
  coord_free(bas);
  coord_free(rot_bas);
  coord_free(rot_nor);
  coord_free(faux);
  basis_free(a);
  basis_free(b);
  basis_free(rot_a);
  free(bas_name);

  free(R[0]);
  free(R[1]);
  free(R[2]);
  free(R);
  R = NULL;
  
  return (0);
} /* end of main */
