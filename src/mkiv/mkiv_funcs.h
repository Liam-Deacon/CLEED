#ifndef MKIV_FUNCS_H
#define MKIV_FUNCS_H

#include "mkiv_def.h"
#include "file_functs.h"

int calca(float *kappa, float *en_old, float energy,
      Vector a[], float *range, float range_min, float rel_range, 
      Vector *scale, float scale_min, Vector rel_scale);
               
int calcoi(int nspot, Spot spot[], float range, ImageMatrix *image,
           ImageMatrix *imask);

int calcbase(int naux, Spot aux[], Vector a[],
               float ratio, int distance, int trip_max, float cor);
               
int calcspotpos(Vector a[], int ndom, Domain superl[], 
                int spot_max, int *nspot, Spot spot[], 
                int nexcl, Lindex excl[], ImageMatrix *imask, 
                float router, float rinner, float *radius, 
                float energy, float ratio, float k_10, Vector *scale,
                float angle, float verh, float acci, float accb);
  
int conv_tif2mat(tifvalues *tifval, ImageMatrix *mat_image);

int conv_mat2tif(ImageMatrix *mat_image, tifvalues *tif_image);

int drawbound(ImageMatrix *image, ImageMatrix *imask, Coord *center,
              float router, float rinner, int write, char* fname);

int drawell(int nspot, Spot spot[], ImageMatrix *image, 
            Vector *scale, float angle, float verh);

int drawgrid(ImageMatrix *image, int write, char *fname);

char *filename(char *name, size_t size, const char *ref_name, int n);

int fimax4(int nspot, Spot spot[], int step, float range, ImageMatrix *image,
           ImageMatrix *imask);

int getdomain (const char *path, const char *buffer, struct domain *superlat);

int getindices(FILE *fp, const char *path, int ndesi, struct lindex desi[], 
               int *nref, struct lindex ref[], int *nexcl, 
               struct lindex excl[]);

int get_int(int nspot, Spot spot[], ImageMatrix *image, ImageMatrix *imask, Vector *scale,
            float angle, float use_cur, int bg, float mins2n, int verb,
            float verh, float acci, float accb);
               
int line_integer(const char *path, const char *line);

double line_value(const char *path, const char *line);

int mark_reflex(int nspot, Spot spot[], ImageMatrix *image, float thick, float radius, 
                int color, int ind, char *fname);

#ifdef __GNUC__
__attribute__((noreturn))           /* the program stops */
#endif
#ifdef _MSC_VER
__declspec(noreturn) void mkiv_error(const char *format, ...);
#else
void mkiv_error(const char *format, ...) __attribute__((noreturn, format(printf, 1, 2)));
#endif

int mkmask(ImageMatrix *mask, const ImageMatrix *image, const Coord *center,
           float router, float rinner);

/* text in the files with the marked spots, by which they are recognised */
#define MARKED_IMAGE "CLEED mkiv: marked spots"
int out_tif(ImageMatrix *image, char *filename, const char *software);

int plot_indices(ImageMatrix *image, int nspot, struct spot * spot);

#define PIXELS_MAX 100000000 /* max. number of pixels of an image */
int readinp(int verb, char *inp_path, char *param_path, char *ref_name, 
            char *mask_name, int *nstart, int *nstop, int *n_step, 
            struct coord *cen, float *router, float *rinner, int *bg, 
            int *smooth, float *kpl_10, int *ndom, struct domain superlat[], 
            int *ndesi, struct lindex desi[], int *nref, struct lindex ref[], 
            int *nexcl, struct lindex excl[] );

int readtif (tifvalues *tifimage, char *v_input);

int readvar(int verb, char *var_path, char *param_path,
            float *cos_min, float *cos_max, float *verh, 
            float *acci, float *accb, int *distance, int *update, int *step, 
            int *trip_max, float *scale_min, float *range_min, float *s2n_good, 
            float *s2n_bad, int *ref_min, float *sec_range, float *s2n_ref, 
            float *ref_dev, float *bas_rat, float *range, struct vector *scale, 
            float *angle, float *ratio);

#define REF_MAX 100    /* max. number of reference spots */
int ref_inp(int *naux, struct spot *aux, int verb, const char *pos_path);

struct spot *mem4spots(int *spot_max);

int setcontrol(int nspot, Spot spot[], int ndesi, Lindex desi[], 
               int nref, Lindex ref[]);

int spot_visible(float xx, float yy, ImageMatrix *imask, Vector *scale,
                 float angle, float verh, float acci, float accb);

int sign(ImageMatrix *image, unsigned char chr, int xx, int yy, unsigned short value);
               
void sort_spots(struct spot spot[], int nspot);

const char *timestamp();

int writetif (tifvalues *tifimage, char *v_output, const char *software);
            
#endif /* MKIV_FUNCS_H */
