@echo off
set "SOAR_HOME=%~dp0"
if "%SOAR_HOME:~-1%"=="\" set "SOAR_HOME=%SOAR_HOME:~0,-1%"
set "PATH=%SOAR_HOME%;%PATH%"
start "" javaw -Djava.library.path="%SOAR_HOME%" -jar "%SOAR_HOME%\SoarJavaDebugger.jar" %*

