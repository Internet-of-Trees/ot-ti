#
#  Copyright (c) 2019, The OpenThread Authors.
#  All rights reserved.
#
#  Redistribution and use in source and binary forms, with or without
#  modification, are permitted provided that the following conditions are met:
#  1. Redistributions of source code must retain the above copyright
#     notice, this list of conditions and the following disclaimer.
#  2. Redistributions in binary form must reproduce the above copyright
#     notice, this list of conditions and the following disclaimer in the
#     documentation and/or other materials provided with the distribution.
#  3. Neither the name of the copyright holder nor the
#     names of its contributors may be used to endorse or promote products
#     derived from this software without specific prior written permission.
#
#  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
#  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
#  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
#  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
#  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
#  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
#  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
#  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
#  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
#  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
#  POSSIBILITY OF SUCH DAMAGE.
#

set(COMMON_INCLUDES
    ${OT_PUBLIC_INCLUDES}
    ${TI_PUBLIC_INCLUDES}
    ${PROJECT_SOURCE_DIR}/openthread/examples/platforms
    ${PROJECT_SOURCE_DIR}/openthread/src/core
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP
    ${TI_SIMPLELINK_SDK_DIR}/kernel/freertos
    ${TI_SIMPLELINK_SDK_DIR}/source
    ${TI_SIMPLELINK_SDK_DIR}/source/ti/common/cc26xx/flash_interface
    ${TI_SIMPLELINK_SDK_DIR}/source/ti/common/cc26xx/flash_interface/internal
)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Os -ffunction-sections -fdata-sections")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Os -ffunction-sections -fdata-sections")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--gc-sections")
add_definitions(-DCC13X2P)
set(COMMON_SOURCES
    #main.c 
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/main.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/uapp.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/otstack.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/utils/debug.c
    ${TI_SIMPLELINK_SDK_DIR}/source/ti/common/cc26xx/flash_interface/internal/flash_interface_int_rtos_NVS.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/basic_ot_task.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/otsupport/otrtosapi.c
    ${TI_SIMPLELINK_SDK_DIR}/source/ti/display/Display.c
    ${TI_SIMPLELINK_SDK_DIR}/source/ti/display/DisplayUart2.c
)


if(TI_SIMPLELINK_KERNEL STREQUAL "freertos")
    #list(APPEND COMMON_SOURCES freertos_main.c)


else()
    message(FATAL_ERROR "Unsuported TI_SIMPLELINK_KERNEL: ${TI_SIMPLELINK_KERNEL}")
endif()

if((OT_FTD) AND (NOT TI_SIMPLELINK_DEVICE STREQUAL "cc13x2_cc26x2") AND
    (NOT TI_SIMPLELINK_BOARD STREQUAL "LP_EM_CC2340R5"))
    include(ftd.cmake)
endif()

if((OT_MTD) AND (NOT TI_SIMPLELINK_DEVICE STREQUAL "cc13x2_cc26x2") AND
    (NOT TI_SIMPLELINK_BOARD STREQUAL "LP_EM_CC2340R5"))
include(mtd.cmake)
endif()

if((OT_RCP) AND (NOT TI_SIMPLELINK_DEVICE STREQUAL "cc13x2_cc26x2"))
    include(radio.cmake)
endif()
