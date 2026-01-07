@echo off

chcp 65001 1>nul
@REM chcp 936 1>nul
cd %~dp0
@echo %date%

@REM 打包源文件
set "SRC_FILE=fat.img"
@REM 打包目标文件名称
set "TARGET_FILE=res.bin"


packres.exe -n res -o %TARGET_FILE% %SRC_FILE% 0 -normal 1>nul