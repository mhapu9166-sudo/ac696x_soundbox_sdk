#---------------------加载该Makeifle代码---------------------------
# #源文件目录(相对编译Makefile的相对路径)
# APP_FOLDER_NAME = app
# APP_PATH	= $(APP_FOLDER_NAME)
# #加载Makefile
# -include $(APP_PATH)/Makefile
#------------------------------------------------------------------
# 当前makefile的路径
APP_MAKEFILE_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

#添加宏定义
DEFINES += \
	-DCONFIG_CPU_USER

#头文件结构
INCLUDES += \
	-I$(APP_PATH)/

#源文件结构
c_SRC_UFILES := $(wildcard $(APP_PATH)/*.c) \
				$(wildcard $(APP_PATH)/*/*.c) \
				$(wildcard $(APP_PATH)/*/*/*.c) \
				$(wildcard $(APP_PATH)/*/*/*/*.c) \
				$(wildcard $(APP_PATH)/*/*/*/*/*.c)


#存放编译中间文件目录
OAPP_PATH := $(BUILD_DIR)/$(APP_FOLDER_NAME)

#去除c_SRC_UFILES中的APP_PATH
c_SRC_AFILES    := $(subst $(APP_PATH)/,,$(c_SRC_UFILES))
#.c替换成.c.o
c_uOBJS    := $(c_SRC_AFILES:%.c=%.c.o)
#添加OAPP_PATH
UOBJS      := $(addprefix $(OAPP_PATH)/, $(c_uOBJS))
#.o替换成.d
b_uOBJS 	:= $(UOBJS:%.o=%.d)

#模块依赖添加到sdk依赖中
OBJS 		:= $(UOBJS)	$(OBJS)
#模块o文件添加到sdk o文件列表中
DEP_FILES 	:= $(b_uOBJS) $(DEP_FILES)

#编译app
app: $(UOBJS) all
	$(info +LINK $@)
#清除app编译文件
capp:
	$(QUITE) $(RM) $(OAPP_PATH)

#模块c编译成o/d文件
$(OAPP_PATH)/%.c.o: $(APP_PATH)/%.c
	$(info +CC $< $@)
	$(QUITE) $(MKDIR) $(@D)
	$(QUITE) $(CC) $(CFLAGS) $(DEFINES) $(INCLUDES) -MM -MT $@ $< -o $(@:.o=.d)
	$(QUITE) $(CC) $(CFLAGS) $(DEFINES) $(INCLUDES) -c $< -o $@