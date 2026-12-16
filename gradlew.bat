@echo off
set VERSION=8.10.2
if not defined GRADLE_USER_HOME set GRADLE_USER_HOME=%USERPROFILE%\.gradle
set DIST=%GRADLE_USER_HOME%\wrapper\dists\gradle-%VERSION%-bin\local
if not exist "%DIST%\gradle-%VERSION%\bin\gradle.bat" (
  if not exist "%DIST%" mkdir "%DIST%"
  powershell -NoProfile -Command "Invoke-WebRequest -Uri https://services.gradle.org/distributions/gradle-%VERSION%-bin.zip -OutFile '%DIST%\gradle.zip'; Expand-Archive -Force '%DIST%\gradle.zip' '%DIST%'"
)
call "%DIST%\gradle-%VERSION%\bin\gradle.bat" -p "%~dp0" %*
