@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "root=%~dp0"
setlocal EnableDelayedExpansion
echo OpenComanche   /   Choose a player
echo.
echo   1   Enhanced   Voxel HD desktop
echo   2   Faithful   Indexed DOS presentation
echo   3   OpenXR     Experimental headset cockpit
echo.
set "mode=1"
set /p "mode=Player [1]: "
set "player="
if "!mode!"=="1" set "player=enhanced"
if "!mode!"=="2" set "player=faithful"
if "!mode!"=="3" set "player=openxr"
if not defined player (
    echo Enter 1, 2 or 3.
    goto failed
)
if not defined LOCALAPPDATA (
    echo No local profile directory. See README.md for manual launch.
    goto failed
)
echo.
echo Paste or drag each folder here. See README.md for setup.
if not defined COMANCHE_INSTALL set /p "COMANCHE_INSTALL=Installed game folder containing COMANCHE.EXE: "
if not defined COMANCHE_CD set /p "COMANCHE_CD=CD payload folder containing C1.DTA: "
set "install=!COMANCHE_INSTALL:"=!"
set "cddata=!COMANCHE_CD:"=!"
if not defined install goto missing
if not defined cddata goto missing
if not exist "!install!\COMANCHE.EXE" goto missing
if not exist "!install!\COMANCHE.NAM" goto missing
if not exist "!cddata!\C1.DTA" goto missing
set "profile=!LOCALAPPDATA!\OpenComanche\!player!"
echo Profile: !profile!
"!root!comanche_!player!.exe" "!install!\." "!cddata!\." "!profile!"
if errorlevel 1 (
    if "!player!"=="openxr" echo Check the OpenXR loader, active runtime and headset. See README.md.
    goto failed
)
exit /b 0

:missing
echo Check the installation and CD folders. Original game data is required.
:failed
pause
exit /b 1
