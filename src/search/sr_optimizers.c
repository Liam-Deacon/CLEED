/*********************************************************************
 *                       SR_OPTIMIZERS.C
 *
 *  Optimizer registry + configuration helpers for SEARCH (csearch).
 *********************************************************************/

// cppcheck-suppress missingIncludeSystem
#include <limits.h>
// cppcheck-suppress missingIncludeSystem
#include <math.h>
// cppcheck-suppress missingIncludeSystem
#include <stdlib.h>
// cppcheck-suppress missingIncludeSystem
#include <string.h>
// cppcheck-suppress missingIncludeSystem
#include <strings.h>
// cppcheck-suppress missingIncludeSystem
#include <errno.h>

#include "search.h"
#include "search_optimizer.h"

typedef int (*sr_optimizer_run_fn)(int ndim, real dpos, const char *bak_file,
                                   const char *log_file);

typedef struct sr_optimizer_entry {
  sr_optimizer_def def;
  const char *aliases[8];
  sr_optimizer_run_fn run;
} sr_optimizer_entry;

static int sr_run_simplex(int ndim, real dpos, const char *bak_file,
                          const char *log_file)
{
  SR_SX(ndim, dpos, bak_file, log_file);
  return 0;
}

static int sr_run_powell(int ndim, real dpos, const char *bak_file,
                         const char *log_file)
{
  SR_PO(ndim, dpos, bak_file, log_file);
  return 0;
}

static int sr_run_sa(int ndim, real dpos, const char *bak_file,
                     const char *log_file)
{
  SR_SA(ndim, dpos, bak_file, log_file);
  return 0;
}

static int sr_run_ga(int ndim, real dpos, const char *bak_file,
                     const char *log_file)
{
  (void)ndim;
  (void)dpos;
  (void)bak_file;
  (void)log_file;
  SR_NOT_IMPLEMENTED_ERROR("genetic algorithm");
  return -1;
}

static int sr_run_pso(int ndim, real dpos, const char *bak_file,
                      const char *log_file)
{
  sr_pso(ndim, dpos, bak_file, log_file);
  return 0;
}

static int sr_run_de(int ndim, real dpos, const char *bak_file,
                     const char *log_file)
{
  sr_de(ndim, dpos, bak_file, log_file);
  return 0;
}

static int sr_run_scan(int ndim, real dpos, const char *bak_file,
                       const char *log_file)
{
  sr_scan(ndim, dpos, bak_file, log_file);
  return 0;
}

static const sr_optimizer_entry sr_optimizers[] = {
    {
        .def = {
            .name = "simplex",
            .primary = "si",
            .description = "simplex method",
            .aliases_help = "sx, simplex",
            .type = SR_SIMPLEX,
            .implemented = 1,
            .uses_delta = 1,
            .is_default = 1,
        },
        .aliases = {"si", "sx", "simplex", NULL},
        .run = sr_run_simplex,
    },
    {
        .def = {
            .name = "powell",
            .primary = "po",
            .description = "Powell's method",
            .aliases_help = "powell",
            .type = SR_POWELL,
            .implemented = 1,
            .uses_delta = 1,
            .is_default = 0,
        },
        .aliases = {"po", "powell", NULL},
        .run = sr_run_powell,
    },
    {
        .def = {
            .name = "annealing",
            .primary = "sa",
            .description = "simulated annealing",
            .aliases_help = "anneal, annealing",
            .type = SR_SIM_ANNEALING,
            .implemented = 1,
            .uses_delta = 1,
            .is_default = 0,
        },
        .aliases = {"sa", "anneal", "annealing", "simulated", "simulated-annealing", NULL},
        .run = sr_run_sa,
    },
    {
        .def = {
            .name = "genetic",
            .primary = "ga",
            .description = "genetic algorithm",
            .aliases_help = "genetic",
            .type = SR_GENETIC,
            .implemented = 0,
            .uses_delta = 0,
            .is_default = 0,
        },
        .aliases = {"ga", "genetic", "genetic-algorithm", NULL},
        .run = sr_run_ga,
    },
    {
        .def = {
            .name = "pso",
            .primary = "ps",
            .description = "particle swarm optimisation",
            .aliases_help = "pso, swarm",
            .type = SR_PSO,
            .implemented = 1,
            .uses_delta = 1,
            .is_default = 0,
        },
        .aliases = {"ps", "pso", "swarm", NULL},
        .run = sr_run_pso,
    },
    {
        .def = {
            .name = "differential evolution",
            .primary = "de",
            .description = "differential evolution",
            .aliases_help = "de, differential",
            .type = SR_DIFFERENTIAL_EVOLUTION,
            .implemented = 1,
            .uses_delta = 1,
            .is_default = 0,
        },
        .aliases = {"de", "differential", "differential-evolution", NULL},
        .run = sr_run_de,
    },
    {
        .def = {
            .name = "scan",
            .primary = "sc",
            .description = "rough scan, then simplex searches from the best places",
            .aliases_help = "scan",
            .type = SR_SCAN,
            .implemented = 1,
            .uses_delta = 1,
            .is_default = 0,
        },
        .aliases = {"sc", "scan", NULL},
        .run = sr_run_scan,
    },
};

static const sr_optimizer_entry *sr_optimizer_entry_by_type(int type)
{
  for (size_t i = 0; i < sr_optimizer_count(); i++) {
    if (sr_optimizers[i].def.type == type) {
      return &sr_optimizers[i];
    }
  }
  return NULL;
}

static int sr_optimizer_matches(const char *name,
                                const sr_optimizer_entry *entry)
{
  if (!name || !entry) {
    return 0;
  }
  for (size_t i = 0; entry->aliases[i] != NULL; i++) {
    const char *alias = entry->aliases[i];
    if (alias[0] == '\0') {
      continue;
    }
    if (strcasecmp(name, alias) == 0) {
      return 1;
    }
  }
  return 0;
}

void sr_optimizer_config_init(sr_optimizer_config *cfg)
{
  if (!cfg) return;
  cfg->max_evals = 0;
  cfg->max_iters = 0;
  cfg->seed = 0;
  cfg->pso_swarm_size = 0;
  cfg->pso_inertia = (real)0.0;
  cfg->pso_c1 = (real)0.0;
  cfg->pso_c2 = (real)0.0;
  cfg->pso_vmax = (real)0.0;
  cfg->de_population = 0;
  cfg->de_weight = (real)0.0;
  cfg->de_crossover = (real)0.0;
  cfg->de_init_span = (real)0.0;
  cfg->repeats = 0;
  cfg->scan_points = 0;
  cfg->scan_span = (real)0.0;
}

static int sr_optimizer_read_int_env(const char *name, int *out_value)
{
  char *end = NULL;
  const char *raw = getenv(name);
  long parsed = 0;

  if (!raw || !out_value) {
    return 0;
  }
  errno = 0;
  parsed = strtol(raw, &end, 10);
  if (end == raw || errno == ERANGE || parsed <= 0 || parsed > INT_MAX) {
    return 0;
  }
  *out_value = (int)parsed;
  return 1;
}

static int sr_optimizer_read_seed_env(const char *name, uint64_t *out_value)
{
  char *end = NULL;
  const char *raw = getenv(name);
  unsigned long long parsed = 0;

  if (!raw || !out_value) return 0;
  errno = 0;
  parsed = strtoull(raw, &end, 10);
  /* CSEARCH_SEED=0 means "use the default seed", so ignore it here. */
  if (end == raw || errno == ERANGE || parsed == 0) return 0;
  *out_value = (uint64_t)parsed;
  return 1;
}

static int sr_optimizer_read_real_env(const char *name, real *out_value)
{
  char *end = NULL;
  const char *raw = getenv(name);
  double parsed = 0.0;

  if (!raw || !out_value) return 0;
  errno = 0;
  parsed = strtod(raw, &end);
  if (end == raw || errno == ERANGE || !(parsed > 0.0 && parsed <= 1.e30)) return 0;
  *out_value = (real)parsed;
  return 1;
}

void sr_optimizer_config_from_env(sr_optimizer_config *cfg)
{
  if (!cfg) return;
  (void)sr_optimizer_read_int_env("CSEARCH_MAX_EVALS", &cfg->max_evals);
  (void)sr_optimizer_read_int_env("CSEARCH_MAX_ITERS", &cfg->max_iters);
  (void)sr_optimizer_read_seed_env("CSEARCH_SEED", &cfg->seed);
  (void)sr_optimizer_read_int_env("CSEARCH_PSO_SWARM", &cfg->pso_swarm_size);
  (void)sr_optimizer_read_real_env("CSEARCH_PSO_INERTIA", &cfg->pso_inertia);
  (void)sr_optimizer_read_real_env("CSEARCH_PSO_C1", &cfg->pso_c1);
  (void)sr_optimizer_read_real_env("CSEARCH_PSO_C2", &cfg->pso_c2);
  (void)sr_optimizer_read_real_env("CSEARCH_PSO_VMAX", &cfg->pso_vmax);
  (void)sr_optimizer_read_int_env("CSEARCH_DE_POP", &cfg->de_population);
  (void)sr_optimizer_read_real_env("CSEARCH_DE_WEIGHT", &cfg->de_weight);
  (void)sr_optimizer_read_real_env("CSEARCH_DE_CR", &cfg->de_crossover);
  (void)sr_optimizer_read_real_env("CSEARCH_DE_SPAN", &cfg->de_init_span);
  (void)sr_optimizer_read_int_env("CSEARCH_REPEAT", &cfg->repeats);
  (void)sr_optimizer_read_int_env("CSEARCH_SCAN_POINTS", &cfg->scan_points);
  (void)sr_optimizer_read_real_env("CSEARCH_SCAN_SPAN", &cfg->scan_span);
}

void sr_optimizer_config_apply(const sr_optimizer_config *cfg)
{
  if (!cfg) return;
  sr_amoeba_eval_limit = (cfg->max_evals > 0) ? cfg->max_evals : MAX_ITER_AMOEBA;
  sr_eval_limit = (cfg->max_evals > 0) ? cfg->max_evals : 0;
  if (cfg->max_iters > 0) {
    sr_powell_iter_limit = cfg->max_iters;
    sr_sa_iter_limit = cfg->max_iters;
    sr_pso_iter_limit = cfg->max_iters;
    sr_de_iter_limit = cfg->max_iters;
    sr_scan_iter_limit = cfg->max_iters;
  } else {
    sr_powell_iter_limit = MAX_ITER_POWELL;
    sr_sa_iter_limit = MAX_ITER_SA;
    sr_pso_iter_limit = MAX_ITER_PSO;
    sr_de_iter_limit = MAX_ITER_DE;
    sr_scan_iter_limit = MAX_ITER_SCAN;
  }
  if (cfg->max_evals > 0) {
    sr_pso_eval_limit = cfg->max_evals;
    sr_de_eval_limit = cfg->max_evals;
    sr_scan_eval_limit = cfg->max_evals;
  } else {
    sr_pso_eval_limit = MAX_EVAL_PSO;
    sr_de_eval_limit = MAX_EVAL_DE;
    sr_scan_eval_limit = MAX_EVAL_SCAN;
  }
  sa_idum = (cfg->seed > 0) ? cfg->seed : 0;
  if (cfg->pso_swarm_size > 0) {
    sr_pso_swarm_size = cfg->pso_swarm_size;
  }
  if (cfg->pso_inertia > 0.0) {
    sr_pso_inertia = cfg->pso_inertia;
  }
  if (cfg->pso_c1 > 0.0) {
    sr_pso_c1 = cfg->pso_c1;
  }
  if (cfg->pso_c2 > 0.0) {
    sr_pso_c2 = cfg->pso_c2;
  }
  if (cfg->pso_vmax > 0.0) {
    sr_pso_vmax = cfg->pso_vmax;
  }
  if (cfg->de_population > 0) {
    sr_de_population = cfg->de_population;
  }
  if (cfg->de_weight > 0.0) {
    sr_de_weight = cfg->de_weight;
  }
  if (cfg->de_crossover > 0.0) {
    sr_de_crossover = cfg->de_crossover;
  }
  if (cfg->de_init_span > 0.0) {
    sr_de_init_span = cfg->de_init_span;
  }
  sr_simplex_repeats = (cfg->repeats > 0) ? cfg->repeats : 0;
  if (cfg->scan_points > 0) {
    sr_scan_points = cfg->scan_points;
  }
  if (cfg->scan_span > 0.0) {
    sr_scan_span = cfg->scan_span;
  }
}

static int sr_optimizer_config_is_default(const sr_optimizer_config *cfg)
{
  if (!cfg) return 1;
  if (cfg->max_evals > 0) return 0;
  if (cfg->max_iters > 0) return 0;
  if (cfg->seed != 0) return 0;
  return 1;
}

static void sr_optimizer_log_int(FILE *output, const char *label, int value)
{
  if (!output || !label) return;
  if (value > 0) {
    fprintf(output, " %s=%d", label, value);
  } else {
    fprintf(output, " %s=default", label);
  }
}

static void sr_optimizer_log_seed(FILE *output, const char *label, uint64_t value)
{
  if (!output || !label) return;
  if (value > 0) {
    fprintf(output, " %s=%llu", label, (unsigned long long)value);
  } else {
    fprintf(output, " %s=default", label);
  }
}

void sr_optimizer_log_config(FILE *output, const sr_optimizer_config *cfg)
{
  if (!output) return;
  if (!cfg) return;

  fprintf(output, "=> Optimizer config:");
  if (sr_optimizer_config_is_default(cfg)) {
    fprintf(output, " defaults\n");
    return;
  }

  sr_optimizer_log_int(output, "max_evals", cfg->max_evals);
  sr_optimizer_log_int(output, "max_iters", cfg->max_iters);
  sr_optimizer_log_seed(output, "seed", cfg->seed);

  if (cfg->pso_swarm_size > 0) {
    fprintf(output, " pso_swarm=%d", cfg->pso_swarm_size);
  } else {
    fprintf(output, " pso_swarm=default");
  }

  if (cfg->pso_inertia > 0.0) {
    fprintf(output, " pso_inertia=%.3f", (double)cfg->pso_inertia);
  } else {
    fprintf(output, " pso_inertia=default");
  }

  if (cfg->pso_c1 > 0.0) {
    fprintf(output, " pso_c1=%.3f", (double)cfg->pso_c1);
  } else {
    fprintf(output, " pso_c1=default");
  }

  if (cfg->pso_c2 > 0.0) {
    fprintf(output, " pso_c2=%.3f", (double)cfg->pso_c2);
  } else {
    fprintf(output, " pso_c2=default");
  }

  if (cfg->pso_vmax > 0.0) {
    fprintf(output, " pso_vmax=%.3f", (double)cfg->pso_vmax);
  } else {
    fprintf(output, " pso_vmax=default");
  }

  if (cfg->de_population > 0) {
    fprintf(output, " de_pop=%d", cfg->de_population);
  } else {
    fprintf(output, " de_pop=default");
  }

  if (cfg->de_weight > 0.0) {
    fprintf(output, " de_weight=%.3f", (double)cfg->de_weight);
  } else {
    fprintf(output, " de_weight=default");
  }

  if (cfg->de_crossover > 0.0) {
    fprintf(output, " de_cr=%.3f", (double)cfg->de_crossover);
  } else {
    fprintf(output, " de_cr=default");
  }

  if (cfg->de_init_span > 0.0) {
    fprintf(output, " de_span=%.3f", (double)cfg->de_init_span);
  } else {
    fprintf(output, " de_span=default");
  }

  fprintf(output, "\n");
}

size_t sr_optimizer_count(void)
{
  return sizeof(sr_optimizers) / sizeof(sr_optimizers[0]);
}

const sr_optimizer_def *sr_optimizer_at(size_t index)
{
  if (index >= sr_optimizer_count()) {
    return NULL;
  }
  return &sr_optimizers[index].def;
}

const sr_optimizer_def *sr_optimizer_by_name(const char *name)
{
  size_t i;
  if (!name) {
    return NULL;
  }
  for (i = 0; i < sr_optimizer_count(); i++) {
    if (sr_optimizer_matches(name, &sr_optimizers[i])) {
      return &sr_optimizers[i].def;
    }
  }
  return NULL;
}

const sr_optimizer_def *sr_optimizer_by_type(int type)
{
  const sr_optimizer_entry *entry = sr_optimizer_entry_by_type(type);
  return entry ? &entry->def : NULL;
}

int sr_optimizer_run(const sr_optimizer_def *opt, const sr_optimizer_config *cfg,
                     int ndim, real dpos, const char *bak_file,
                     const char *log_file)
{
  const sr_optimizer_entry *entry = NULL;
  if (!opt) {
    return -1;
  }

  entry = sr_optimizer_entry_by_type(opt->type);
  if (!entry || !entry->run) {
    return -1;
  }

  sr_optimizer_config_apply(cfg);
  return entry->run(ndim, dpos, bak_file, log_file);
}

void sr_optimizer_print_help(FILE *output)
{
  size_t i;
  if (!output) {
    return;
  }
  for (i = 0; i < sr_optimizer_count(); i++) {
    const sr_optimizer_def *def = &sr_optimizers[i].def;
    fprintf(output, "                          '%s' = %s",
            def->primary, def->description);
    if (def->aliases_help && def->aliases_help[0] != '\0') {
      fprintf(output, " (aliases: %s)", def->aliases_help);
    }
    if (!def->implemented) {
      fprintf(output, " (not implemented)");
    }
    if (def->is_default) {
      fprintf(output, " (default)");
    }
    fprintf(output, "\n");
  }
}

int sr_parse_int_arg(const char *val, int *out)
{
  char *end = NULL;
  long parsed;
  if (!val || !out) return 0;
  errno = 0;
  parsed = strtol(val, &end, 10);
  if (end == val || errno == ERANGE || parsed <= 0 || parsed > INT_MAX) return 0;
  *out = (int)parsed;
  return 1;
}

int sr_parse_real_arg(const char *val, real *out)
{
  char *end = NULL;
  double parsed;
  if (!val || !out) return 0;
  errno = 0;
  parsed = strtod(val, &end);
  if (end == val || errno == ERANGE || !(parsed > 0.0 && parsed <= 1.e30)) return 0;
  *out = (real)parsed;
  return 1;
}

int sr_parse_seed_arg(const char *val, uint64_t *out)
{
  char *end = NULL;
  unsigned long long parsed;
  if (!val || !out) return 0;
  errno = 0;
  parsed = strtoull(val, &end, 10);
  if (end == val || errno == ERANGE) return 0;
  *out = (uint64_t)parsed;
  return 1;
}

int sr_optimizer_use_saved(int ndim, real *best, real *best_val)
{
  if (sr_search == NULL || sr_search->par_min == NULL) return 1;    /* no structures, but another function */
  if (!(sr_search->rtot_min < HUGE_VAL)) return 0;
  for (int j = 1; j <= ndim; j++) best[j] = sr_search->par_min[j];
  *best_val = sr_search->rtot_min;
  return 1;
}

void sr_optimizer_log_results(FILE *log_stream, const char *name, int ndim,
                              int evals, real *best, real best_val)
{
  if (!log_stream || !name || !best) return;
  fprintf(log_stream, "\n=> No. of function evaluations in %s: %3d\n", name, evals);
  if (!sr_optimizer_use_saved(ndim, best, &best_val)) return;
  fprintf(log_stream, "=> Best parameter set:\n");
  for (int j = 1; j <= ndim; j++) {
    fprintf(log_stream, "%.6f ", (double)best[j]);
  }
  fprintf(log_stream, "\n");
  fprintf(log_stream, "=> Best function value:\n");
  fprintf(log_stream, "rmin = %.6f\n", (double)best_val);
}

void sr_optimizer_log_limit(FILE *log_stream, int evals, int max_evals)
{
  if (!log_stream) return;
  fprintf(log_stream, "\n=> The search has stopped at the largest number of %s\n",
          evals >= max_evals ? "calculations (--max-evals)" : "iterations (--max-iters)");
}

uint64_t sr_optimizer_get_seed(void)
{
  if (sa_idum < 0) {
    return (uint64_t)(-sa_idum);
  } else if (sa_idum > 0) {
    return (uint64_t)sa_idum;
  }
  return 0;
}
