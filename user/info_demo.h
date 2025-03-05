#include "includes.h"
#include "boot.h"
#include "asm/sfc_norflash_api.h"
#include "tone_player.h"
#include "media/audio_base.h"

#ifndef __INFO_DEMO_H__
#define __INFO_DEMO_H__

#define INFO_AUDIO_CODING   AUDIO_CODING_MP3//user提示音解码类型
//ini RESERVED_CONFIG 区路径 "mnt/sdfile/app/"
// #define USER_INFO_PATH  "mnt/sdfile/app/user"
//ini RESERVED_EXPAND_CONFIG 区路径 ""mnt/sdfile/EXT_RESERVED/"
#define USER_INFO_PATH  "mnt/sdfile/EXT_RESERVED/user3"


bool info_is_info_tone(char *path);
void info_set_dec_type(u32 *type);
#endif