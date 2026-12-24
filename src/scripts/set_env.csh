#! /bin/csh
# Sets the variables for CLEED in csh and tcsh (one angle of incidence, without symmetry):
#     setenv CLEED_HOME <folder of CLEED>
#     source $CLEED_HOME/bin/set_env.csh
if (! $?CLEED_HOME) setenv CLEED_HOME ~/CLEED   # home directory for CLEED
setenv CLEED_PHASE "$CLEED_HOME/phase"          # path to phase shift files
setenv CSEARCH_LEED "$CLEED_HOME/bin/cleed_nsym" # path to the LEED program
setenv CSEARCH_RFAC "$CLEED_HOME/bin/crfac"     # path to the R factor program
