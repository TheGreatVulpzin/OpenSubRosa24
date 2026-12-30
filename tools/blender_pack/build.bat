@echo off
rem Builds build\blender_pack\dump.exe (32 bit) from the sources of the game. Run it from any folder.
rem /FORCE leaves the names open that these files name and the dump never calls (OpenAL, the network, the menus).
where cl >nul 2>nul && goto have_cl
if not defined VCVARS set VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars32.bat
call "%VCVARS%" >nul 2>nul || (echo ERROR: vcvars32.bat not found & exit /b 1)
:have_cl
cd /d "%~dp0\..\.."
set OUT=build\blender_pack
if not exist %OUT% mkdir %OUT%
if exist %OUT%\dump.exe del %OUT%\dump.exe
set T=src\client\textures
set G=src\game
set C=src\common
set F=/nologo /MP4 /std:c11 /Od /W3 /arch:IA32 /utf-8 /D_CRT_SECURE_NO_WARNINGS /D_WINSOCK_DEPRECATED_NO_WARNINGS /DSR_CLIENT_NATIVE ^
 /Isrc\include /Isrc\platform /Isrc\client /Isrc\client\native /Ithird_party\glee /Isrc\common /Isrc\net /Isrc\game
rem The data files have the names of other files, so they have their own folder.
if not exist %OUT%\data mkdir %OUT%\data
cl /c %F% src\client\data\*.c /Fo:%OUT%\data\ || exit /b 1
cl %F% ^
 tools\blender_pack\dump.c %T%\models.c %T%\model_parts.c %T%\head_models.c %T%\small_models.c %T%\type_models.c %T%\item_models.c ^
 %T%\cash_model.c %T%\mesh_edit.c %T%\noise.c %T%\textures.c %T%\upload.c ^
 src\client\math\*.c src\client\setup\identifiers.c src\client\render\frame_models.c src\client\render\sprites.c ^
 %G%\asset_ids.c %G%\object_types.c %G%\vehicle_types.c %G%\item_types.c %G%\bullets.c %G%\human_body.c %G%\city_objects.c ^
 %G%\building_types.c %G%\area.c ^
 %C%\vectors.c %C%\random.c %C%\numeric.c %C%\util.c ^
 src\platform\os_calls.c src\platform\x87_math_client.c ^
 %OUT%\data\*.obj /Fo:%OUT%\ /Fe:%OUT%\dump.exe /link /LARGEADDRESSAWARE /FORCE:UNRESOLVED opengl32.lib user32.lib gdi32.lib ws2_32.lib shell32.lib
if not exist %OUT%\dump.exe exit /b 1
exit /b 0
