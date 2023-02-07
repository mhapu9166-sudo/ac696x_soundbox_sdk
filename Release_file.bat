@echo off
cd %~dp0
chcp 65001 1>nul
@REM chcp 936 1>nul
set "Package_Path=%cd%"

@REM 客户名称
set "Customer=JL"
@REM 项目名称 如果值为GIT_Branch 那么会项目名称则使用git分支名称
set "Project=GIT_Branch"
@REM 主控
set "IC=AC696N"
@REM SDK版本
set "SDK_VERSION=1.7.0"
@REM 软件版本 预留 没有可以注释掉 备份升级会更加版本号升级
@REM set "SOFT_VERSION=1.0.0"
@REM tools 路径
set "TOOLS_SOURCE=cpu\br25\tools"
@REM app.bin 目录
set "APP_BIN_PATH=%TOOLS_SOURCE%\soundbox\standard\"
@REM Lod bat
set "LOD_BAT=%TOOLS_SOURCE%\download.bat"
@REM FW文件
set "FW_FILE=%APP_BIN_PATH%\jl_isd.fw"
@REM Log 文件
set "LOG_FILE=%APP_BIN_PATH%\info.log"
@REM 发布文件目录
set "RELEASE_PATH=release"
@REM application目录 子模块
set "APPLICATION_PATH=application"
@REM 是否开启git 远程仓库检测
set "GET_CHECK_EN=Y"
@REM 是否开启app git 远程仓库检测
set "APP_GET_CHECK_EN=Y"
@REM 打包源 目录或者文件 没有的注释掉
set "PACKAGE_SOURCE1=%TOOLS_SOURCE%"
@REM set "PACKAGE_SOURCE2=LICENSE"
@REM set "PACKAGE_SOURCE3=Makefile"
@REM set "PACKAGE_SOURCE4=AC701N.depend"
@REM set "PACKAGE_SOURCE5=cpu\br28\tools"
@REM set "PACKAGE_SOURCE6=cpu\br28\tools"
@REM set "PACKAGE_SOURCE7=cpu\br28\tools"

@REM 不需要打包的文件类型
@REM set "EXCLUDE_TYPE1=*.key"
@REM set "EXCLUDE_TYPE2=*.key"
@REM set "EXCLUDE_TYPE3=*.key"
@REM set "EXCLUDE_TYPE4=*.key"
@REM set "EXCLUDE_TYPE5=*.key"
@REM set "EXCLUDE_TYPE6=*.key"
@REM set "EXCLUDE_TYPE7=*.key"

@REM 备份sdk源码路径 针对以前692的项目没有使用最新的打包流程
@REM set "SDK_BACK_PATH=Source_code\AC692x_SDK_release_V2.4"

@REM 运行打包处理
call  C:\usertool\run.bat %1