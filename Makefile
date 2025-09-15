TARGET = libDataTransfer.so
# 生成个自动版本头文件
VERSION_STRING = "V2.00"
DATE_STRING :=`date "+20%y-%m-%d_%k:%M:%S"`

# 创建include目录（如果不存在）
$(shell mkdir -p include)

# 定义版本文件生成函数
define RECORD_VERSION_TIME
    @echo "#define VER_AUTO 1" > include/auto_version.h
    @echo "#define VERSION \"$(VERSION_STRING)\"" >> include/auto_version.h
    @echo "#define COMPILEDATE \"$(DATE_STRING)\"" >> include/auto_version.h
    @echo "版本文件已生成: include/auto_version.h"
endef

CROSS_COMPILE := /opt/toolchain/gcc-linaro-7.3.1-2018.05-x86_64_aarch64-linux-gnu/bin/aarch64-linux-gnu-
CC := $(CROSS_COMPILE)gcc
CXX := $(CROSS_COMPILE)g++

LIB_DEP += -Wl,-Bstatic -lPocoJSON -lPocoNet -lPocoFoundation -Wl,-Bdynamic -lpthread -ldl
LIB_DIR = -L./ArtcLib $(LIB_DEP)
#LIB_DIR += -Wl,-rpath=/data/ipc/ArtcLib

SRC_DIRS = ./src .
INCLUDE_DIRS = ./include .

LDFLAGS += 
CFLAGS += $(addprefix -I, $(INCLUDE_DIRS))
CFLAGS += -Wall -Werror -fvisibility=hidden -fPIC -O0
CXXFLAGS += $(addprefix -I, $(INCLUDE_DIRS))
CXXFLAGS += -Wall -fvisibility=hidden -fPIC -O0 -std=c++11

VPATH = $(foreach dir,$(SRC_DIRS),$(dir):)
SRCS_C := $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))
SRCS_CPP = $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.cpp))
SRC_O = $(SRCS_C:.c=.o)
SRC_O += $(SRCS_CPP:.cpp=.o)

OBJDIR = objs
OBJS = $(addprefix $(OBJDIR)/,$(notdir $(SRC_O)))

SUFFIXES += .d
DEPFILES := $(OBJS:.o=.d)
NODEPS := clean distclean

all: $(TARGET)

ifeq "$(findstring $(MAKECMDGOALS),$(NODEPS))"  ""
  -include $(DEPFILES)
endif

$(TARGET): $(OBJS)
	@echo " [LINK] $@"
	$(CXX) $(LDFLAGS) $^ -fPIC -shared -o $@ $(LIB_DIR)
	$(call RECORD_VERSION_TIME)

$(OBJDIR)/%.o: %.c $(OBJDIR)/%.d
	@echo " [CC] $<"
	@$(CC) $(CFLAGS) -o $@ -c $< $(INC_DIR) $(LIB_DIR)

$(OBJDIR)/%.d: %.c
	@echo " [DEP] $<"
	@mkdir -p $(OBJDIR)
	@$(CC) $(CFLAGS) $(INC_DIR) -M -MT "$(patsubst %.c,$(OBJDIR)/%.o,$<)" $< -MF $@

$(OBJDIR)/%.o: %.cpp | $(OBJDJR)
	@echo " [CXX] $<"
	@$(CXX) $(CXXFLAGS) -o $@ -c $< $(INC_DIR) $(LIB_DIR)

$(OBJDIR)/%.d: %.cpp
	@echo " [CXX] [DEP] $<"
	@mkdir -p $(OBJDIR)
	@$(CXX) $(CFLAGS) $(INC_DIR) -M -MT "$(patsubst %.cpp,$(OBJDIR)/%.o,$<)" $< -MF $@


.PHONY:clean

clean:
	@echo " [CLEAN] ..."
	@cp -ad $(TARGET) $(TARGET).bak
	@rm -rf $(TARGET) $(OBJDIR)
