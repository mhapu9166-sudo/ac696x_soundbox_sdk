/**
 * @file tal_memory.c
 * @brief This is tal_memory file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

// #include "tuya_cloud_types.h"

// #include "string.h"
#include "typedef.h"
// #include "stdint.h"
#include "tuya_iot_config.h"
#include "malloc.h"
#include "tkl_memory.h"
#include "tal_memory.h"


/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/




TUYA_WEAK_ATTRIBUTE VOID_T* tal_malloc(SIZE_T size)
{
    return malloc(size);
}

TUYA_WEAK_ATTRIBUTE VOID_T tal_free(VOID_T* ptr)
{
    free(ptr);
}

TUYA_WEAK_ATTRIBUTE VOID_T* tal_calloc(SIZE_T nitems, SIZE_T size)
{
    printf("%s:%d\n", __func__, __LINE__);
    if (nitems == 0 || size == 0) {
        return NULL; // 如果数量或大小为0，直接返回NULL
    }

    size_t total_size = nitems * size;
    if (total_size / nitems != size) {
        printf("Integer overflow detected\n");
        return NULL; // 检测整数溢出
    }

    void* ptr = malloc(total_size);
    if (ptr == NULL) {
        printf("Failed to allocate memory\n");
        return NULL; // 分配内存失败
    }

    memset(ptr, 0, total_size); // 将分配的内存初始化为零
    return ptr;
}

TUYA_WEAK_ATTRIBUTE VOID_T* tal_realloc(VOID_T* ptr, SIZE_T size)
{
    // printf("%s:%d addr=%p size=%d\n", __func__, __LINE__, ptr, size);
    if (ptr == NULL) {
        return malloc(size);
    }
    if (size == 0) {
        free(ptr);
        return NULL;
    }

    size_t* header = (size_t*)((char*)ptr - sizeof(size_t));
    
    size_t old_user_size = (*header & 0xFFFF) - 8; 
    
    // printf("old_user_size = %d\n", old_user_size);

    void* new_ptr = malloc(size);
    if (!new_ptr) return NULL;

    size_t copy_size = old_user_size < size ? old_user_size : size;
    memcpy(new_ptr, ptr, copy_size);

    free(ptr);
    return new_ptr;
}

TUYA_WEAK_ATTRIBUTE INT32_T tal_system_get_free_heap_size(VOID_T)
{
    return 100 * 1024;
}

