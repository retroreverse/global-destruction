@echo off
rem Native Windows Borland C++ 5.0 (BCC32 + TLINK32) build for HVSGD.DLL (Worldgroup 3.x NT)
if "%BC5%"=="" set BC5=C:\BC5
if "%WGDEV%"=="" set WGDEV=C:\WGDEV
if not exist obj mkdir obj
if not exist out mkdir out
set CFLAGS=-c -3 -Od -k- -a4 -WM -D_RTLDLL -K -w- -DGCWINNT -DBTVFILE=DFAFILE -DMSGFILE=HMCVFILE -Dfar= -D_far= -D__far= -Dnear= -Dhuge=
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\HVSGD.obj ..\SRC\HVSGD.CPP
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\PROKEY.obj ..\SRC\PROKEY.CPP
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\PLAYERS.obj ..\SRC\PLAYERS.CPP
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\MSGFILE.obj ..\SRC\MSGFILE.CPP
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\MAPP.obj ..\SRC\MAPP.CPP
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\BTFILE.obj ..\SRC\BTFILE.CPP
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\HVSDBG.obj ..\SRC\HVSDBG.C
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\HYPER.obj ..\SRC\HYPER.CPP
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 %CFLAGS% -I. -I..\SRC -I%WGDEV%\INC -I%BC5%\INCLUDE -oobj\wg3_compat.obj wg3_compat.c
if errorlevel 1 exit /b 1
%BC5%\BIN\TLINK32 -V3.10 -Tpd -ap -m -s -L%BC5%\LIB %BC5%\LIB\C0D32.OBJ obj\HVSGD.obj+obj\PROKEY.obj+obj\PLAYERS.obj+obj\MSGFILE.obj+obj\MAPP.obj+obj\BTFILE.obj+obj\HVSDBG.obj+obj\HYPER.obj+obj\wg3_compat.obj,out\HVSGD.DLL,out\HVSGD.MAP,%BC5%\LIB\CW32MTI.LIB+%BC5%\LIB\IMPORT32.LIB+%WGDEV%\LIB\wgserver.lib+%WGDEV%\LIB\galgsbl.lib+%WGDEV%\LIB\galme.lib,HVSGD.DEF
if errorlevel 1 exit /b 1
%BC5%\BIN\BCC32 -I%BC5%\INCLUDE -L%BC5%\LIB -eobj\CRCTAIL.EXE ..\SRC\CRCTAIL.C
if errorlevel 1 exit /b 1
obj\CRCTAIL.EXE out\HVSGD.DLL
if errorlevel 1 exit /b 1
if exist HVSGD.MSG %WGDEV%\BIN\WGSMSX.EXE HVSGD.MSG
echo Built out\HVSGD.DLL
