# =============================================================================
# Name        : CMakeLists.txt
# Part of     : SDK
# Description : app_bln_sample build
#
# Copyright (c) 2012 Comptel Corporation. All rights reserved.
#
# This material, including documentation and any related computer programs, is
# protected by copyright controlled by Comptel Corporation. All rights are
# reserved. Copying, including reproducing, storing, adapting or translating,
# any or all of this material requires the prior written consent of Comptel
# Corporation. This material also contains confidential information which may
# not be disclosed to others without the prior written consent of Comptel
# Corporation.
# =============================================================================

include_directories(${PROJECT_SOURCE_DIR}/)
include_directories(${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})

file(GLOB HEADERS *.h)
file(GLOB SOURCES *.c)

sdk_add_application(pgw_filt_valid
  HEADERS ${HEADERS} SOURCES ${SOURCES} XML "cfg.xml"
  LIBRARIES sample LINK_LIBRARIES rt
  PKG_NAME "EL_CFG_TT_VALIDATIOP" PKG_VERSION "1.0.0"
  API_DOCUMENT)

