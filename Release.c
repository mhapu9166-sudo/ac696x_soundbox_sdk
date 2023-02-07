#include "app_config.h"
cd %~dp0

#ifndef CONFIG_DEBUG_ENABLE
start "" "Release_file.bat "
#else
// start "" "Release_file.bat " "app"
#endif