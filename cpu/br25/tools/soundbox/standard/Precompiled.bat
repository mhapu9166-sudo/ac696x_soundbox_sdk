@echo off
cd %~dp0

set "FILE_SOURCE=*.ck"
set "FILE_TARGET=info.ini"

if exist "C:\usertool\clang.exe" ( 
    echo check clang ok 
) else if exist "%cd%\%FILE_TARGET%" (
    echo C:\usertool no clang.exe
    exit
) 

if exist "%cd%\%FILE_SOURCE%" (
    echo %FILE_SOURCE%
    del .\*.c -y
    ren %FILE_SOURCE% *.c
) else if  exist "%cd%\*.c" (
    echo *.c
) else (
    echo no *.txt or *.c file
    pause
    exit
)

C:\usertool\clang.exe -D__LD__ -E -P *.c -o %FILE_TARGET%