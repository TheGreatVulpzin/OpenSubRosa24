@echo off
rem Builds build\launcher\subvulpes-client-recorder.exe, the small launcher of the client recorder.
setlocal
cd /d "%~dp0..\.."
set NET=%WINDIR%\Microsoft.NET\Framework\v4.0.30319
if not exist build\launcher mkdir build\launcher
"%NET%\csc.exe" /nologo /target:winexe /optimize+ /out:build\launcher\subvulpes-client-recorder.exe ^
    /r:System.Windows.Forms.dll /r:System.Drawing.dll tools\launcher\ClientRecorder.cs
if errorlevel 1 exit /b 1
echo Built build\launcher\subvulpes-client-recorder.exe
