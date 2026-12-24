@ECHO OFF
REM Sets the variables for CLEED in this window, several angles of incidence and with symmetry:
REM     CALL "C:\cleed\bin\set_env_aoi_csym.bat"
IF NOT DEFINED CLEED_HOME FOR %%I IN ("%~dp0..") DO SET "CLEED_HOME=%%~fI"
SET "CLEED_PHASE=%CLEED_HOME%\phase"
SET "CSEARCH_LEED=%CLEED_HOME%\bin\caoi_leed.exe"
SET "CAOI_LEED=%CLEED_HOME%\bin\cleed_sym.exe"
SET "CSEARCH_RFAC=%CLEED_HOME%\bin\caoi_rfac.exe"
SET "CAOI_RFAC=%CLEED_HOME%\bin\crfac.exe"
