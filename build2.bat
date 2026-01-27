@echo off
setlocal EnableExtensions

:: WARNING:
:: Must be executed from project root directory using `scripts\bbuild.bat`

:: Setup Script Variables
for %%I in (.) do set projectname=%%~nxI

set generator="Ninja"
set compilecommand=cmake --build build
set buildcommand=cmake -B=build -G=%generator%
set debugger=devenv /debugexe
:: set debugger=raddbg

echo Use -h to display available commands.
echo:
goto GETOPTS

:Help
echo -b to build.
echo -br to build release.
echo -brd to build release with debug info.
echo -mb to build haikal meta.
echo -mc to compile haikal meta.
echo -c to compile. (colored, preserves exit code)
echo -cr to compile and run. (colored, runs only if build succeeds)
echo -crd to compile and run with debugger. (colored, runs only if build succeeds)
echo -r to run exe.
echo -x to clean up.
goto :eof

:Build
mkdir build
%buildcommand% "-DCMAKE_BUILD_TYPE=Debug"
goto :eof

:BuildRelease
mkdir build
%buildcommand% "-DCMAKE_BUILD_TYPE=Release"
goto :eof

:BuildReleaseDebug
mkdir build
%buildcommand% "-DCMAKE_BUILD_TYPE=RelWithDebInfo"
goto :eof

:CompileColor
call extern\haikal\build\haikal.exe

powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$out = [System.IO.Path]::GetTempFileName();" ^
  "$err = [System.IO.Path]::GetTempFileName();" ^
  "$p = Start-Process -FilePath 'cmd.exe' -ArgumentList '/c', '%compilecommand%' -NoNewWindow -Wait -PassThru -RedirectStandardOutput $out -RedirectStandardError $err;" ^
  "Get-Content -LiteralPath $out, $err | ForEach-Object { " ^
  "  $l = $_; " ^
  "  if ($l -match '(^|: )fatal error|error C\d+|: error:') { Write-Host $l -ForegroundColor Red } " ^
  "  elseif ($l -match 'link(\.exe)?: fatal error LNK\d+|LINK : fatal error LNK\d+|fatal error LNK\d+|error LNK\d+|LNK\d+') { Write-Host $l -ForegroundColor Red } " ^
  "  elseif ($l -match 'unresolved external symbol|referenced in function|fatal error LNK1120|fatal error LNK1179') { Write-Host $l -ForegroundColor Red } " ^
  "  elseif ($l -match 'warning C\d+|: warning:') { Write-Host $l -ForegroundColor Yellow } " ^
  "  elseif ($l -match 'note:') { Write-Host $l -ForegroundColor Cyan } " ^
  "  elseif ($l -match '^FAILED:') { Write-Host $l -ForegroundColor Red } " ^
  "  elseif ($l -match '^\[\d+/\d+\]') { Write-Host $l -ForegroundColor DarkGray } " ^
  "  else { Write-Host $l } " ^
  "};" ^
  "Remove-Item -LiteralPath $out, $err -Force;" ^
  "exit $p.ExitCode"

exit /b %errorlevel%

:Compile
call :CompileColor
exit /b %errorlevel%

:CompileRun
call :CompileColor
if errorlevel 1 exit /b %errorlevel%
build\%projectname%.exe
goto :eof

:CompileRunDebugger
call :CompileColor
if errorlevel 1 exit /b %errorlevel%
%debugger% build\%projectname%.exe
goto :eof

:MetaBuild
echo Building haikal.
pushd extern\haikal
call scripts\build.bat -x
call scripts\build.bat -b
popd
goto :eof

:MetaCompile
echo Compile haikal.
pushd extern\haikal
call scripts\build.bat -c
popd
goto :eof

:Run
build\%projectname%.exe
goto :eof

:CleanUp
echo Destroy build folder.
rmdir /S /Q build
goto :eof

:GETOPTS
if /I "%1" == "-h" call :Help
if /I "%1" == "-b" call :Build
if /I "%1" == "-br" call :BuildRelease
if /I "%1" == "-brd" call :BuildReleaseDebug
if /I "%1" == "-mb" call :MetaBuild
if /I "%1" == "-mc" call :MetaCompile
if /I "%1" == "-c" call :Compile
if /I "%1" == "-cr" call :CompileRun
if /I "%1" == "-crd" call :CompileRunDebugger
if /I "%1" == "-r" call :Run
if /I "%1" == "-x" call :CleanUp
shift
if not "%1" == "" call :Epilogue
:Epilogue
goto :eof
