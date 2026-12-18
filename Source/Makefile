.DEFAULT_GOAL := vst3
NAME = Chispa
FILES_DSP = Chispa.cpp
FILES_UI = Editor.cpp
UI_TYPE = cairo
DPF_PATH = DPF
DPF_BUILD_DIR = build
DPF_TARGET_DIR = ../bin
ifeq ($(MULTI),1)
NAME = ChispaMulti
DPF_BUILD_DIR = build-multi
endif
include DPF/Makefile.plugins.mk
ifneq ($(HAVE_DGL),true)
$(error Cairo and X11 development files required for the editor)
endif
all: vst3
BUILD_CXX_FLAGS += -std=c++20 -fno-fast-math -I../../Common/include -Ivendor
ifeq ($(MULTI),1)
BUILD_CXX_FLAGS += -DCHISPA_MULTI
endif
ifeq ($(PKG_CONFIG),false)
EXTRA_UI_LIBS += -l:libcairo.so.2 -l:libX11.so.6 -l:libXext.so.6 -l:libXrandr.so.2
endif
