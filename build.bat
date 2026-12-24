@echo off
setlocal
cd /d "%~dp0d6\work"
set WATCOM=..\..\watcom
set PATH=..\..\watcom\binnt;..\..\watcom\binw;..\..\tasm;%PATH%
set INCLUDE=..\..\watcom\h;..\..\watcom\h\nt;..\..\dxsdk\inc
set LIB=..\..\dxsdk\lib
set TZ=EST5EDT
set WCC386=
set WPP386=

rem The original was compiled in D:\d6\work and linked on 8 December 2000 at 10:02:11.
rem Both are stored in deep6.exe, so they are given here.
if exist ..\..\clock.exe goto make
wcc386 -zq -bt=nt -mf -s -ox -fo=..\..\clock.obj ..\..\clock.c
wlink option quiet, start=clock_ system nt name ..\..\clock file ..\..\clock library kernel32
if not exist ..\..\clock.exe goto end

:make
wmake "CC=wcc386 -nm=D:\d6\work\$[&.c" "CPP=wpp386 -nm=D:\d6\work\$[&.cpp" "LINK=..\..\clock 2000 12 8 10 2 11 wlink" "RC=..\..\clock 2000 12 8 10 2 13 wrc"
:end
pause
