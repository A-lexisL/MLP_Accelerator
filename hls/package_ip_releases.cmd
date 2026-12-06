@echo off
setlocal
set "REPO=%~dp0.."
for %%I in ("%REPO%") do set "REPO=%%~fI"
set "BUILD=%REPO%\..\MLP_HLS_BUILD"
for %%I in ("%BUILD%") do set "BUILD=%%~fI"
set "LOG=%BUILD%\ip_release_logs"
if not exist "%LOG%" mkdir "%LOG%"
echo P0 baseline IP package
set "COMP=%BUILD%\mlp_baseline"
call :package_one P0_baseline
if errorlevel 1 exit /b 1
echo P1A hidden parallel IP package
set "COMP=%BUILD%\P1_hidden_parallel\mlp_p1a"
call :package_one P1A_hidden_parallel
if errorlevel 1 exit /b 1
echo P2A hidden/output dataflow IP package
set "COMP=%BUILD%\P2_hidden_output_dataflow\mlp_p2a"
call :package_one P2A_hidden_output_dataflow
if errorlevel 1 exit /b 1
echo All three package commands completed. Logs: "%LOG%"
exit /b 0
:package_one
if not exist "%COMP%\hls_config.cfg" (echo Missing config: "%COMP%" & exit /b 2)
if not exist "%COMP%\hls\syn\report\mlp_wrapper_csynth.rpt" (echo Missing prior synthesis: "%COMP%" & exit /b 2)
if not exist "%COMP%\hls\sim\report\mlp_wrapper_cosim.rpt" (echo Missing prior CoSim: "%COMP%" & exit /b 2)
call vitis-run --mode hls --package --config "%COMP%\hls_config.cfg" --work_dir "%COMP%" > "%LOG%\%~1.package.log" 2>&1
if errorlevel 1 (echo Package FAIL: %~1. See "%LOG%\%~1.package.log" & exit /b 1)
set "RELEASE=%REPO%\releases\ip\%~1"
if "%~1"=="P0_baseline" set "IP_NAME=mlp_wrapper_p0"
if "%~1"=="P1A_hidden_parallel" set "IP_NAME=mlp_wrapper_p1a"
if "%~1"=="P2A_hidden_output_dataflow" set "IP_NAME=mlp_wrapper_p2a"
if not exist "%COMP%\%IP_NAME%.zip" (echo Package returned success but ZIP missing: "%COMP%\%IP_NAME%.zip" & exit /b 1)
if not exist "%RELEASE%" mkdir "%RELEASE%"
copy /y "%COMP%\%IP_NAME%.zip" "%RELEASE%\%IP_NAME%.zip" > nul
if errorlevel 1 (echo Release copy FAIL: %~1 & exit /b 1)
echo Package PASS and release ZIP copied: %~1
exit /b 0
