/*********************************************************************
  Shared helpers for selecting CLEED symmetry mode.
*********************************************************************/

#ifndef CLEED_MODE_H
#define CLEED_MODE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Selection of the calculation with or without symmetry.
 * @ingroup leed_fn_program
 */
typedef enum {
  CLEED_MODE_AUTO = 0,  /**< depends on the input files */
  CLEED_MODE_SYM,       /**< with symmetry (cleed_sym) */
  CLEED_MODE_NSYM,      /**< without symmetry (cleed_nsym) */
  CLEED_MODE_INVALID    /**< wrong value */
} cleed_mode_t;

cleed_mode_t cleed_parse_mode_value(const char *value);
int cleed_detect_symmetry_file(const char *path, int *has_symmetry);

/* Oblique incidence (it:) or vibrations with nd3 are only possible without the use of
   symmetry. Return -1 if the file cannot be read. */
int cleed_detect_nsym_only_file(const char *path, int *nsym_only);

#ifdef __cplusplus
}
#endif

#endif /* CLEED_MODE_H */
