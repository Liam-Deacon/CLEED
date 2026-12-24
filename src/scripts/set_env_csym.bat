@ECHO OFF
REM Sets the variables for CLEED in this window, one angle of incidence and with symmetry:
REM     CALL "C:\cleed\bin\set_env_csym.bat"
IF NOT DEFINED CLEED_HOME FOR %%I IN ("%~dp0..") DO SET "CLEED_HOME=%%~fI"
SET "CLEED_PHASE=%CLEED_HOME%\phase"
SET "CSEARCH_LEED=%CLEED_HOME%\bin\cleed_sym.exe"
SET "CSEARCH_RFAC=%CLEED_HOME%\bin\crfac.exe"
