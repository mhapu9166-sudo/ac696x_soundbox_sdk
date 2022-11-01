#include "app_config.h"
// #define RELEASE_EN

cd %~dp0
#ifndef CONFIG_DEBUG_ENABLE//elease.cmd
start "" "./Release_file.bat "
#endif