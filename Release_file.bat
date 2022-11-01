@echo off
cd %~dp0
chcp 65001 1>nul
@REM chcp 936 1>nul
set "Package_Path=%cd%"

@REM 客户名称
set "Customer=JBD"
@REM 项目名称 如果值为GIT_Branch 那么会项目名称则使用git分支名称
set "Project=GIT_Branch"
@REM 主控
@REM set "IC=AC6965E4"
set "IC=AC696N"
@REM SDK版本
set "SDK_VERSION=1.1.1"
@REM 发布文件目录
set "RELEASE_PATH=release"
@REM 打包源 目录或者文件
set "PACKAGE_SOURCE=cpu\br25\tools"
@REM Lod bat
set "LOD_BAT=cpu\br25\tools\download.bat"
@REM FW文件
set "FW_FILE=cpu\br25\tools\soundbox\standard\jl_isd.fw"
@REM Log 文件
set "LOG_FILE=cpu\br25\tools\soundbox\standard\info.log"
@REM 是否开启git 远程仓库检测
set "GET_CHECK_EN=Y"
@REM 备份sdk源码路径 针对以前692的项目没有使用最新的打包流程
@REM set "SDK_BACK_PATH=Source_code\AC692x_SDK_release_V2.4"
@REM 不需要打包的文件类型 只能设置一个类型更多类型可以在C:\usertool\7z\7z.bat中设置
@REM set "EXCLUDE_TYPE=*.key"

@REM 运行打包处理
call  C:\usertool\run.bat


pause
exit