/*********************************************************************
  file contains functions:

  leed_bulk_write
  leed_bulk_read

  Save the bulk reflection matrix of one energy and read it again.

  The file has one record per energy: a mark, a list of all numbers which
  determine the matrix, the matrix, and a checksum. leed_bulk_read compares
  the list with the current calculation. A matrix of another bulk, energy or
  list of beams is an error.
*********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "leed.h"

/* Another number for each change of the format or of the calculation */
static const char mark[16] = "CLEED bulk 3\n";

typedef struct
{
  size_t n, size;
  real *val;
  const char **what;             /* for messages */
} bulk_key;

static void add(bulk_key *key, const char *what, real val)
{
  if(key->n == key->size)
  {
    key->size = 2*key->size + 256;
    key->val = (real *)realloc(key->val, key->size * sizeof(real));
    key->what = (const char **)realloc(key->what, key->size * sizeof(char *));
    if( (key->val == NULL) || (key->what == NULL) )
    {
      fprintf(STDERR, "*** error (leed_bulk): allocation error\n");
      exit(1);
    }
  }
  key->val[key->n] = val;
  key->what[key->n ++] = what;
}

static void add_list(bulk_key *key, const char *what, const real *val, int n)
{
  int i;
  for(i = 0; i < n; i ++) add(key, what, val[i]);
}

static void key_free(bulk_key *key)
{
  free(key->val);
  free(key->what);
}

/* checksum (FNV-1a, 64 bit) of n more numbers */
static unsigned long long checksum(unsigned long long sum, const real *val, size_t n)
{
  const unsigned char *byte = (const unsigned char *)val;
  size_t i;
  for(i = 0; i < n*sizeof(real); i ++) sum = (sum ^ byte[i]) * 1099511628211ULL;
  return sum;
}
#define CHECKSUM_START 14695981039346656037ULL

/* The wave numbers and directions of the beams are calculated from the energy, the
   optical potential, the lattice and the incidence, which must all be the same, and
   from the superstructure, which is only compared through the beams. Programs which
   were compiled with other options can differ in the last digit. */
static const char beam_values[] = "beams";
#define BEAM_TOLERANCE 1.e-13

static int count_beams(const leed_beam_t *beams)
{
  int n;
  for(n = 0; ! IS_EQUAL_REAL(beams[n].k_par, F_END_OF_LIST); n ++) { ; }
  return n;
}

/* All numbers which are used to calculate the bulk reflection matrix */
static bulk_key key_make(const leed_cryst_t *bulk, const leed_var_t *v_par,
                         const leed_beam_t *beams)
{
  bulk_key key = {0, 0, NULL, NULL};
  int i, j, n;

  add(&key, "energy", v_par->eng_v);
  add(&key, "optical potential", v_par->eng_r);
  add(&key, "optical potential", v_par->eng_i);
  add_list(&key, "angle of incidence", v_par->k_in + 1, 2);
  add(&key, "accuracy (ep)", v_par->epsilon);
  add(&key, "angular momentum (lm)", v_par->l_max);

  add(&key, "symmetry", bulk->n_rot);
  add(&key, "symmetry", bulk->n_mir);
  for(i = 0; i < bulk->n_mir; i ++) add(&key, "symmetry", bulk->alpha[i]);
  add_list(&key, "unit cell", bulk->a + 1, 4);

  add(&key, "number of layers", bulk->nlayers);
  for(i = 0; i < bulk->nlayers; i ++)
  {
    const leed_layer_t *layer = bulk->layers + i;

    add(&key, "number of atoms", layer->natoms);
    add(&key, "layer", layer->periodic);
    add(&key, "layer", layer->rel_area);
    add_list(&key, "layer", layer->a_lat + 1, 4);
    add_list(&key, "symmetry", layer->reg_shift + 1, 2);
    add_list(&key, "distance of layers", layer->vec_from_last + 1, 3);
    for(j = 0; j < layer->natoms; j ++)
    {
      const leed_atom_t *atom = layer->atoms + j;
      const struct mat_str *tl = v_par->p_tl[atom->type];

      if(layer->natoms > 1) add_list(&key, "atom position", atom->pos + 1, 3);
      n = tl->rows * tl->cols;
      add(&key, "phase shifts", n);
/* phase shifts and vibrations at this energy */
      add_list(&key, "phase shifts or vibrations", tl->rel + 1, n);
      add_list(&key, "phase shifts or vibrations", tl->iel + 1, n);
    }
  }

  n = count_beams(beams);
  add(&key, "number of beams", n);
  for(i = 0; i < n; i ++)
  {
    add(&key, beam_values, beams[i].set);
    add_list(&key, beam_values, beams[i].k_r, 4);
    add_list(&key, beam_values, beams[i].k_i, 4);
    add(&key, beam_values, beams[i].phi);
    add(&key, beam_values, beams[i].n_eqb_b);
    add_list(&key, beam_values, beams[i].k_x_sym, beams[i].n_eqb_b);
    add_list(&key, beam_values, beams[i].k_y_sym, beams[i].n_eqb_b);
    add_list(&key, beam_values, beams[i].k_p_sym, beams[i].n_eqb_b);
  }
  return key;
}

/********************************************************************/

int leed_bulk_write(FILE *file, mat R_bulk, const leed_cryst_t *bulk,
                    const leed_var_t *v_par, const leed_beam_t *beams)

/*********************************************************************
  Save the reflection matrix R_bulk for the energy in v_par and the beams
  of this energy.

  RETURN VALUE: 1 if ok, -1 if failed.
*********************************************************************/
{
  bulk_key key = key_make(bulk, v_par, beams);
  size_t n_el = (size_t)count_beams(beams) * count_beams(beams);
  unsigned long long sum, n_key = key.n;            /* 8 bytes on all systems */
  int ok = ((size_t)R_bulk->rows * R_bulk->cols == n_el);

  if(ok)
  {
    sum = checksum(CHECKSUM_START, key.val, key.n);
    sum = checksum(sum, R_bulk->rel + 1, n_el);
    sum = checksum(sum, R_bulk->iel + 1, n_el);
    ok = (fwrite(mark, sizeof(mark), 1, file) == 1)
      && (fwrite(&n_key, sizeof(n_key), 1, file) == 1)
      && (fwrite(key.val, sizeof(real), key.n, file) == key.n)
      && (fwrite(R_bulk->rel + 1, sizeof(real), n_el, file) == n_el)
      && (fwrite(R_bulk->iel + 1, sizeof(real), n_el, file) == n_el)
      && (fwrite(&sum, sizeof(sum), 1, file) == 1)
      && (fflush(file) == 0);
  }

  key_free(&key);
  if(ok) return 1;
#ifdef ERROR
  fprintf(STDERR, "*** error (leed_bulk_write): could not write the bulk matrix\n");
#endif
  return -1;
}

/********************************************************************/

mat leed_bulk_read(mat R_bulk, FILE *file, const leed_cryst_t *bulk,
                   const leed_var_t *v_par, const leed_beam_t *beams)

/*********************************************************************
  Read the next reflection matrix. It must have been saved for the same
  bulk, energy and beams.

  RETURN VALUE: R_bulk (may have been allocated), NULL if failed.
*********************************************************************/
{
  bulk_key key = key_make(bulk, v_par, beams);
  char head[sizeof(mark)];
  const char *error = NULL, *what = NULL;
  size_t n, i;
  unsigned long long sum = CHECKSUM_START, saved, n_key = 0;
  real val = 0.;
  mat R = NULL;

  if( (fread(head, sizeof(head), 1, file) != 1) || (fread(&n_key, sizeof(n_key), 1, file) != 1) )
    error = "no matrix";
  else if(memcmp(head, mark, sizeof(mark)) != 0)
    error = "not a file with bulk matrices of this version";
  else
  {
    for(i = 0; (error == NULL) && (what == NULL) && (i < n_key) && (i < key.n); i ++)
    {
      if(fread(&val, sizeof(val), 1, file) != 1) error = "incomplete file";
      else if( (val != key.val[i]) &&
               ! ((key.what[i] == beam_values) && (R_fabs(val - key.val[i]) <= BEAM_TOLERANCE)) )
        what = key.what[i];
      sum = checksum(sum, &val, 1);
    }
    if( (error == NULL) && (what == NULL) && (n_key != key.n) ) what = "number of values";
  }

  if( (error == NULL) && (what == NULL) )
  {
    int n_beams = count_beams(beams);

    n = (size_t)n_beams * n_beams;
    R = matalloc(R_bulk, n_beams, n_beams, NUM_COMPLEX);
    if( (R == NULL) || (fread(R->rel + 1, sizeof(real), n, file) != n)
        || (fread(R->iel + 1, sizeof(real), n, file) != n)
        || (fread(&saved, sizeof(saved), 1, file) != 1) )
    {
      R = NULL;
      error = "incomplete file";
    }
    else if(saved != checksum(checksum(sum, R->rel + 1, n), R->iel + 1, n))
    {
      R = NULL;
      error = "damaged file";
    }
  }

#ifdef ERROR
  if(what != NULL)
    fprintf(STDERR, "*** error (leed_bulk_read): the bulk matrix for %.2f eV was "
            "saved for another calculation (%s)\n", v_par->eng_v*HART, what);
  else if(error != NULL)
    fprintf(STDERR, "*** error (leed_bulk_read): %s for %.2f eV\n",
            error, v_par->eng_v*HART);
#endif
  key_free(&key);
  return R;
}
