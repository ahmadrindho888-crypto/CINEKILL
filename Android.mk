LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_CPP_EXTENSION := .cpp .cc
LOCAL_MODULE    := CineKill
LOCAL_SRC_FILES := main.cpp mod/logger.cpp
LOCAL_CFLAGS    += -O2 -mfloat-abi=softfp -DNDEBUG
LOCAL_CXXFLAGS  += -std=c++17
LOCAL_C_INCLUDES += $(LOCAL_PATH)
LOCAL_LDLIBS    += -llog
include $(BUILD_SHARED_LIBRARY)
