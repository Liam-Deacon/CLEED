/*********************************************************************
 *                           PATTERN.C
 *
 *  Copyright 1993-2014 Georg Held
 *  Copyright 2014 Liam Deacon
 *
 *  Licensed under GNU General Public License 3.0 or later.
 *  Some rights reserved. See COPYING, AUTHORS.
 *
 * @license GPL-3.0+ <http://spdx.org/licenses/GPL-3.0+>
 *
 * Changes:
 *   GH/22.03.93 - creation of the program PATTERN (positions, indices, domains)
 *   LD/20.07.14 - model separated from the drawing
 *********************************************************************/

/*! \file
 *  Model of a LEED pattern: input file, lattices, domains and spots.
 */

#include "pattern.h"
#include "read_number.h"
#include <stdarg.h>
#include <stdint.h>

#define LINE_SIZE 1024        /* longest line of the input file */
#define MAX_ELEMENT 10000.    /* of a superstructure matrix */
#define MIN_RADIUS 0.01       /* with a smaller one the substrate spot 0,0 is larger than the page */
#define WHOLE 0.01            /* deviation from a whole number, for vectors with two or three digits */
#define EDGE 0.001            /* spots on the circle belong to it, also if 1.732 stands for a root */

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/*********************************************************************
 * Input
 *********************************************************************/

/* the input file and its present line */
typedef struct input_t
{
  FILE *file;
  const char *name;
  int number;
  char text[LINE_SIZE];
} input_t;

static void input_error(const input_t *in, const char *format, ...)
{
  va_list arguments;

  fprintf(stderr, "*** error (patt): %s, line %d: ", in->name, in->number);
  va_start(arguments, format);
  vfprintf(stderr, format, arguments);
  va_end(arguments);
  fputc('\n', stderr);
}

static void input_warning(const input_t *in, const char *text)
{
  fprintf(stderr, "* warning (patt): %s, line %d: %s\n", in->name, in->number, text);
}

/* Read the next line which is not empty and no comment, without the blanks at both ends. Returns 0, or 1
   at the end of the file and for lines which are no text. There is a message then, unless "expected",
   the missing contents, is NULL. */
static int next_line(input_t *in, const char *expected)
{
  for (;;)
  {
    size_t n = 0, start;
    int c, too_long = 0, binary = 0;

    in->number++;
    while ((c = getc(in->file)) != EOF && c != '\n')
    {
      if (c == '\0') binary = 1;
      if (n < LINE_SIZE - 1) in->text[n++] = (char)c;
      else too_long = 1;
    }
    in->text[n] = '\0';
    if (c == EOF && n == 0)
    {
      if (expected == NULL) return(1);
      if (ferror(in->file)) input_error(in, "cannot read the file");
      else input_error(in, "the file ends, but %s should follow", expected);
      return(1);
    }

    start = (in->number == 1 && strncmp(in->text, "\357\273\277", 3) == 0) ? 3 : 0;    /* UTF-8 */
    start += strspn(in->text + start, " \t\r");
    if (expected == NULL && (binary || too_long)) return(0);
    if (binary)
    {
      input_error(in, "this is no text file");
      return(1);
    }
    if (in->text[start] == '\0' || in->text[start] == '#') continue;
    if (too_long)
    {
      input_error(in, "the line is too long");
      return(1);
    }
    while (n > start && strchr(" \t\r", in->text[n - 1]) != NULL) n--;
    in->text[n] = '\0';
    memmove(in->text, in->text + start, n - start + 1);
    return(0);
  }
}

/* Read n numbers at the beginning of a line, other text may follow. Returns 0, or 1 with a message. */
static int read_numbers(const input_t *in, const char *text, const char *expected, double *values, int n)
{
  real value = 0.;
  int i;

  for (i = 0; i < n; i++)
  {
    text = read_number(text, " \t#", &value);
    if (text == NULL)
    {
      input_error(in, "%s expected", expected);
      return(1);
    }
    values[i] = value;
  }
  if (read_number(text, " \t#", &value) != NULL)      /* for example "1 5" instead of 1.5 */
    input_warning(in, (n == 1) ? "there is a second number, only the first one is used"
                               : "there are more than two numbers, only the first two are used");
  return(0);
}

static int next_numbers(input_t *in, const char *expected, double *values, int n)
{
  return( next_line(in, expected) || read_numbers(in, in->text, expected, values, n) );
}

/* Read titles and the lattice vector a1. Returns 0, or 1 with a message. */
static int read_titles(input_t *in, pattern_t *pat)
{
  const char *expected = "a title (c) or a1 with two numbers";

  while (next_line(in, expected) == 0)
  {
    char **titles, *title;
    const char *text = in->text + 1;

    if (in->text[0] != 'c') return( read_numbers(in, in->text, expected, pat->a1, 2) );

    text += strspn(text, " \t");
    titles = (char **) realloc(pat->titles, (pat->n_titles + 1) * sizeof(char *));
    if (titles != NULL) pat->titles = titles;
    title = (char *) malloc(strlen(text) + 1);
    if (titles == NULL || title == NULL)
    {
      free(title);
      input_error(in, "not enough memory");
      return(1);
    }
    strcpy(title, text);
    pat->titles[pat->n_titles++] = title;
  }
  return(1);
}

/*********************************************************************
 * Domains
 *********************************************************************/

/* Are all elements whole numbers? Then write them to M_int. */
static int whole_matrix(double M[2][2], int M_int[2][2])
{
  int i, j;

  for (i = 0; i < 2; i++)
    for (j = 0; j < 2; j++)
    {
      if (fabs(M[i][j]) > 1.e6) return(0);
      M_int[i][j] = (int) lround(M[i][j]);
      if (fabs(M[i][j] - M_int[i][j]) > WHOLE) return(0);
    }
  return(1);
}

/* Matrix N of an operation: a1' = N[0][0] a1 + N[0][1] a2 is the rotated or mirrored vector a1. */
static void rotation(const pattern_t *pat, double angle, double N[2][2])
{
  const double *a1 = pat->a1, *a2 = pat->a2;
  const double det = a1[0] * a2[1] - a1[1] * a2[0];
  const double aux = (a1[0] * a2[0] + a1[1] * a2[1]) / det;
  const double c = cos(angle * M_PI / 180.), s = sin(angle * M_PI / 180.);

  N[0][0] = c - aux * s;
  N[0][1] = s * (a1[0] * a1[0] + a1[1] * a1[1]) / det;
  N[1][0] = -s * (a2[0] * a2[0] + a2[1] * a2[1]) / det;
  N[1][1] = c + aux * s;
}

static void mirror(const pattern_t *pat, char axis, double N[2][2])
{
  const double *a1 = pat->a1, *a2 = pat->a2;
  const double det = a1[0] * a2[1] - a1[1] * a2[0];
  const double sign = (axis == 'x') ? 1. : -1.;

  N[0][0] = sign * (a1[0] * a2[1] + a1[1] * a2[0]) / det;
  N[0][1] = -2. * sign * a1[0] * a1[1] / det;
  N[1][0] = 2. * sign * a2[0] * a2[1] / det;
  N[1][1] = -N[0][0];
}

/* Is there an element which is too large? Gives a message. */
static int too_large(const input_t *in, double M[2][2])
{
  int i;

  for (i = 0; i < 4; i++)
    if (!(fabs(M[i / 2][i % 2]) <= MAX_ELEMENT))
    {
      input_error(in, "the matrix has an element larger than %.0f", MAX_ELEMENT);
      return(1);
    }
  return(0);
}

/* A matrix of whole numbers, within the tolerance, is commensurate. It is rounded then, so that vectors,
   positions and indices all belong to the same matrix. */
static void find_commensurate(pattern_domain_t *domain)
{
  int (*m)[2] = domain->M_int;
  int i, j;

  domain->commensurate = whole_matrix(domain->M, m) && (int64_t)m[0][0] * m[1][1] != (int64_t)m[0][1] * m[1][0];
  if (domain->commensurate)
    for (i = 0; i < 2; i++)
      for (j = 0; j < 2; j++) domain->M[i][j] = m[i][j];
}

/* The domain before, rotated or mirrored. Returns 0, or 1 with a message. */
static int change_domain(const input_t *in, const pattern_domain_t *before, double N[2][2], pattern_domain_t *domain)
{
  int i, j;

  for (i = 0; i < 2; i++)
    for (j = 0; j < 2; j++)
      domain->M[i][j] = before->M[i][0] * N[0][j] + before->M[i][1] * N[1][j];

  if (too_large(in, domain->M)) return(1);
  find_commensurate(domain);
  if (before->commensurate && !domain->commensurate)
    input_warning(in, "this domain is incommensurate, but the domain before is commensurate. If the substrate has "
                  "this symmetry, a1 and a2 need more digits");
  return(0);
}

/* Read one domain. Returns 0, or 1 with a message. */
static int read_domain(input_t *in, const pattern_t *pat, size_t i_domain, pattern_domain_t *domain)
{
  double (*M)[2] = domain->M;

  if (next_line(in, "a domain")) return(1);

  if (in->text[0] == 'R' || in->text[0] == 'S')
  {
    const char *text = in->text + 1;
    double N[2][2];

    if (i_domain == 0)
    {
      input_error(in, "the first domain must be a matrix");
      return(1);
    }
    if (in->text[0] == 'R')
    {
      double angle;
      if (read_numbers(in, text, "R and an angle in degrees", &angle, 1)) return(1);
      rotation(pat, angle, N);
    }
    else
    {
      text += strspn(text, " \t");
      if ((text[0] != 'x' && text[0] != 'y') || strchr(" \t#", text[1]) == NULL)
      {
        input_error(in, "Sx or Sy expected");
        return(1);
      }
      mirror(pat, text[0], N);
    }
    if (change_domain(in, &pat->domains[i_domain - 1], N, domain)) return(1);
  }
  else
  {
    if (read_numbers(in, in->text, "two numbers of the matrix, R<angle>, Sx or Sy", M[0], 2) ||
        next_numbers(in, "the second line of the matrix with two numbers", M[1], 2) ||
        too_large(in, M)) return(1);
    if (fabs(M[0][0] * M[1][1] - M[0][1] * M[1][0]) <=
        1.e-9 * (M[0][0] * M[0][0] + M[0][1] * M[0][1] + M[1][0] * M[1][0] + M[1][1] * M[1][1]))
    {
      input_error(in, "the determinant of the matrix is zero");
      return(1);
    }
    find_commensurate(domain);
  }
  return(0);
}

/*********************************************************************
 * Vectors and spots
 *********************************************************************/

void pattern_substrate_vectors(const pattern_t *pat, double g[2][2])
{
  const double *a1 = pat->a1, *a2 = pat->a2;
  const double length_1 = hypot(a1[0], a1[1]), length_2 = hypot(a2[0], a2[1]);
  double scale = 1. / ((length_1 > length_2) ? length_1 : length_2);

  if (a1[0] * a2[1] < a1[1] * a2[0]) scale = -scale;    /* left-handed: a1* points to the side of a1 */

  g[0][0] =  scale * a2[1];
  g[0][1] = -scale * a2[0];
  g[1][0] = -scale * a1[1];
  g[1][1] =  scale * a1[0];
}

void pattern_domain_vectors(const pattern_t *pat, size_t domain, double g[2][2])
{
  const double (*M)[2] = (const double (*)[2]) pat->domains[domain].M;
  const double det = M[0][0] * M[1][1] - M[0][1] * M[1][0];
  double a[2][2];
  int i;

  pattern_substrate_vectors(pat, a);
  for (i = 0; i < 2; i++)
  {
    g[0][i] = (M[1][1] * a[0][i] - M[1][0] * a[1][i]) / det;
    g[1][i] = (M[0][0] * a[1][i] - M[0][1] * a[0][i]) / det;
  }
}

/* Add all points n1 g1 + n2 g2 + origin in the circle to the list, with h = n1 and k = n2. The points are on
   parallel lines with the same n1. This also finds all of them if the angle between g1 and g2 is small.
   If "count" is not NULL, the points are only counted, a line without a point as one, until there are too many.
   Returns 0, or 1 if there is not enough memory. */
static int points_in_circle(double g[2][2], double x, double y, double radius, spot_type_t type, spots_t *spots,
                            double *count)
{
  const double length = hypot(g[1][0], g[1][1]);
  const double ex = g[1][0] / length, ey = g[1][1] / length;    /* direction of the lines */
  const double along = g[0][0] * ex + g[0][1] * ey, distance = g[0][1] * ex - g[0][0] * ey;     /* of two lines */
  const double x_along = x * ex + y * ey, x_across = y * ex - x * ey;
  const double reach = radius * (1. + EDGE);
  const double first = (-reach - x_across) / distance, last = (reach - x_across) / distance;
  double n1, n2;
  spot_t spot;

  memset(&spot, 0, sizeof(spot));
  spot.type = type;
  for (n1 = ceil(fmin(first, last)); n1 <= fmax(first, last); n1++)
  {
    const double across = n1 * distance + x_across;
    const double rest = reach * reach - across * across;
    const double half = (rest > 0.) ? sqrt(rest) / length : 0.;
    const double middle = -(n1 * along + x_along) / length;

    if (count != NULL)
    {
      *count += fmax(1., floor(middle + half) - ceil(middle - half) + 1.);
      if (!(*count <= PATTERN_MAX_SPOTS)) return(0);
      continue;
    }
    for (n2 = ceil(middle - half); n2 <= middle + half; n2++)
    {
      spot.h = n1 + 0.;         /* no -0 */
      spot.k = n2 + 0.;
      spot.x = x + n1 * g[0][0] + n2 * g[1][0];
      spot.y = y + n1 * g[0][1] + n2 * g[1][1];
      if (spots_append(spots, &spot)) return(1);
    }
  }
  return(0);
}

/* Are there too many spots for a picture? They are counted before there is memory for them. Returns 0, 1, or 2
   if there is not enough memory. */
static int too_many_spots(const pattern_t *pat)
{
  double g[2][2], count = 0.;
  spots_t substrate;
  size_t i, j;
  int error;

  spots_init(&substrate);
  pattern_substrate_vectors(pat, g);
  points_in_circle(g, 0., 0., pat->radius, SPOT_GS, NULL, &count);
  if (!(count <= PATTERN_MAX_SPOTS)) return(1);
  error = pattern_substrate_spots(pat, &substrate) ? 2 : 0;

  for (i = 0; i < pat->n_domains && !error; i++)
  {
    pattern_domain_vectors(pat, i, g);
    for (j = 0; j < substrate.n_spots && !error; j++)
    {
      const spot_t *spot = &substrate.list[j];      /* 0,0 for the superstructure itself, others: multiple scattering */

      if (pat->domains[i].commensurate && (spot->h != 0. || spot->k != 0.)) continue;
      points_in_circle(g, spot->x, spot->y, pat->radius, SPOT_SS, NULL, &count);
      error = !(count <= PATTERN_MAX_SPOTS);
    }
  }
  spots_free(&substrate);
  return(error);
}

int pattern_substrate_spots(const pattern_t *pat, spots_t *spots)
{
  const size_t first = spots->n_spots;
  double g[2][2];
  size_t i;

  pattern_substrate_vectors(pat, g);
  if (points_in_circle(g, 0., 0., pat->radius, SPOT_GS, spots, NULL)) return(1);
  for (i = first; i < spots->n_spots; i++)
  {
    spot_t *spot = &spots->list[i];
    snprintf(spot->label, SPOT_LABEL_SIZE, "%.0f,%.0f", spot->h, spot->k);
  }
  return(0);
}

/* Write a fraction in lowest terms to text, whole numbers without denominator. */
static void write_fraction(char *text, size_t size, int64_t numerator, int64_t denominator)
{
  int64_t a = (numerator < 0) ? -numerator : numerator;
  int64_t b = (denominator < 0) ? -denominator : denominator;

  while (b != 0)          /* a: greatest common divisor */
  {
    const int64_t rest = a % b;
    a = b;
    b = rest;
  }
  if (denominator < 0) a = -a;      /* the sign belongs to the numerator */
  numerator /= a;
  denominator /= a;

  if (denominator == 1) snprintf(text, size, "%.0f", (double)numerator);
  else snprintf(text, size, "%.0f/%.0f", (double)numerator, (double)denominator);
}

/* two digits, without "-0.00" and always the same for a 5 as third digit */
static double two_digits(double value)
{
  const double rounded = floor(fabs(value) * 100. + 0.5 + 1.e-6) / 100.;
  return( (value < 0. && rounded > 0.) ? -rounded : rounded );
}

int pattern_domain_spots(const pattern_t *pat, size_t i_domain, spots_t *spots)
{
  const pattern_domain_t *domain = &pat->domains[i_domain];
  const double (*M)[2] = (const double (*)[2]) domain->M;
  const double det = M[0][0] * M[1][1] - M[0][1] * M[1][0];
  const size_t first = spots->n_spots;
  size_t i, j;
  double g[2][2];
  spots_t substrate;
  int error;

  pattern_domain_vectors(pat, i_domain, g);
  if (points_in_circle(g, 0., 0., pat->radius, SPOT_SS, spots, NULL)) return(1);

  for (i = first; i < spots->n_spots; i++)
  {
    spot_t *spot = &spots->list[i];
    const double n1 = spot->h, n2 = spot->k;

    if (domain->commensurate)
    {
      const int (*m)[2] = (const int (*)[2]) domain->M_int;
      const int64_t d = (int64_t)m[0][0] * m[1][1] - (int64_t)m[0][1] * m[1][0];    /* < 0 if mirrored */
      const int64_t h = (int64_t)n1 * m[1][1] - (int64_t)n2 * m[0][1];
      const int64_t k = (int64_t)n2 * m[0][0] - (int64_t)n1 * m[1][0];

      spot->h = (double)h / (double)d;
      spot->k = (double)k / (double)d;
      if (h % d != 0 || k % d != 0)       /* otherwise the substrate has a spot here */
      {
        char text_h[SPOT_LABEL_SIZE / 2 - 2], text_k[SPOT_LABEL_SIZE / 2 - 2];
        write_fraction(text_h, sizeof(text_h), h, d);
        write_fraction(text_k, sizeof(text_k), k, d);
        snprintf(spot->label, SPOT_LABEL_SIZE, "%s, %s", text_h, text_k);
      }
    }
    else
    {
      spot->h = (n1 * M[1][1] - n2 * M[0][1]) / det;
      spot->k = (n2 * M[0][0] - n1 * M[1][0]) / det;
      if (fabs(spot->h - floor(spot->h + 0.5)) >= 0.005 || fabs(spot->k - floor(spot->k + 0.5)) >= 0.005)
        snprintf(spot->label, SPOT_LABEL_SIZE, "%.2f,%.2f", two_digits(spot->h), two_digits(spot->k));
    }
  }
  if (domain->commensurate) return(0);

  /* An incommensurate superstructure has more spots: each beam of the substrate which is in the circle, apart
     from 0,0, is scattered again by the superstructure. The vector of the superstructure may be longer than
     the radius, only the sum must be in the circle. */
  spots_init(&substrate);
  error = pattern_substrate_spots(pat, &substrate);
  for (i = 0; i < substrate.n_spots && !error; i++)
  {
    const spot_t *gs = &substrate.list[i];

    if (gs->h == 0. && gs->k == 0.) continue;
    j = spots->n_spots;
    error = points_in_circle(g, gs->x, gs->y, pat->radius, SPOT_MULTIPLE, spots, NULL);
    while (j < spots->n_spots)
    {
      spot_t *spot = &spots->list[j];
      const double n1 = spot->h, n2 = spot->k;

      if (n1 == 0. && n2 == 0.)
      {
        *spot = spots->list[--spots->n_spots];      /* the beam of the substrate itself */
        continue;
      }
      spot->h = gs->h + (n1 * M[1][1] - n2 * M[0][1]) / det;
      spot->k = gs->k + (n2 * M[0][0] - n1 * M[1][0]) / det;
      j++;
    }
  }
  spots_free(&substrate);
  return(error);
}

int pattern_domain_has(const pattern_t *pat, size_t i_domain, const spot_t *spot)
{
  const double (*M)[2] = (const double (*)[2]) pat->domains[i_domain].M;
  const double n1 = floor(M[0][0] * spot->h + M[0][1] * spot->k + 0.5);
  const double n2 = floor(M[1][0] * spot->h + M[1][1] * spot->k + 0.5);
  double g[2][2], x, y;

  pattern_domain_vectors(pat, i_domain, g);
  x = n1 * g[0][0] + n2 * g[1][0];
  y = n1 * g[0][1] + n2 * g[1][1];
  return( hypot(x - spot->x, y - spot->y) <= pat->radius * EDGE && hypot(x, y) <= pat->radius * (1. + EDGE) );
}

/*********************************************************************
 * Pattern
 *********************************************************************/

/* Read everything into an empty pattern. Returns 0, or 1 with a message. */
static int read_all(input_t *in, pattern_t *pat)
{
  double value, size;
  size_t i;

  if (read_titles(in, pat) || next_numbers(in, "a2 with two numbers", pat->a2, 2)) return(1);
  size = pat->a1[0] * pat->a1[0] + pat->a1[1] * pat->a1[1] + pat->a2[0] * pat->a2[0] + pat->a2[1] * pat->a2[1];
  if (!(fabs(pat->a1[0] * pat->a2[1] - pat->a1[1] * pat->a2[0]) > 1.e-6 * size))
  {
    input_error(in, "the vectors a1 and a2 are parallel or zero");
    return(1);
  }

  if (next_numbers(in, "the radius of the pattern", &pat->radius, 1)) return(1);
  if (!(pat->radius >= MIN_RADIUS))
  {
    input_error(in, "the radius must be %g or larger", MIN_RADIUS);
    return(1);
  }

  if (next_numbers(in, "the number of domains", &value, 1)) return(1);
  if (!(value >= 0. && value <= PATTERN_MAX_SPOTS && value == floor(value)))
  {
    input_error(in, "wrong number of domains");
    return(1);
  }
  pat->domains = (pattern_domain_t *) calloc((size_t)value + 1, sizeof(pattern_domain_t));
  if (pat->domains == NULL)
  {
    input_error(in, "not enough memory");
    return(1);
  }
  for (i = 0; i < (size_t)value; i++)
  {
    if (read_domain(in, pat, i, &pat->domains[i])) return(1);
    pat->n_domains++;
  }

  switch (too_many_spots(pat))
  {
    case 0: break;
    case 1:
      fprintf(stderr, "*** error (patt): %s: the pattern has more than %d spots\n", in->name, PATTERN_MAX_SPOTS);
      return(1);
    default:
      fprintf(stderr, "*** error (patt): %s: not enough memory\n", in->name);
      return(1);
  }
  if (next_line(in, NULL) == 0)
    fprintf(stderr, "* warning (patt): %s: the lines from %d on are not used, because the number of "
            "domains is %lu\n", in->name, in->number, (unsigned long)pat->n_domains);
  return(0);
}

pattern_t *pattern_read(FILE *file, const char *name)
{
  pattern_t *pat = (pattern_t *) calloc(1, sizeof(pattern_t));
  input_t in;

  if (pat == NULL)
  {
    fprintf(stderr, "*** error (patt): not enough memory\n");
    return(NULL);
  }
  in.file = file;
  in.name = name;
  in.number = 0;
  if (read_all(&in, pat))
  {
    pattern_free(pat);
    return(NULL);
  }
  return(pat);
}

void pattern_free(pattern_t *pat)
{
  size_t i;

  if (pat == NULL) return;
  for (i = 0; i < pat->n_titles; i++) free(pat->titles[i]);
  free(pat->titles);
  free(pat->domains);
  free(pat);
}
