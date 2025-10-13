#ifndef __FILE_MANAGER_H__
#define __FILE_MANAGER_H__

#include "system/includes.h"
#include "typedef.h"
#include "system/fs/fs.h"
#include "dev_manager.h"

FILE *file_manager_select(struct __dev *dev, struct vfscan *fs, int sel_mode, int arg, struct __scan_callback *callback);
int file_manager_delete_dir(char *dev_logo, char *folder, u16 folder_len);
int file_manager_insert_file(FILE *d_f, FILE *i_f, u32 fptr);
int file_manager_division_file(FILE *f, char *dev_logo, char *file_name, u32 name_len, u32 fptr, char *buf, u32 buf_len, char *folder);
int file_manager_delete_deal(char *path, char *param, u8 dir_flag);
#endif// __FILE_MANAGER_H__
