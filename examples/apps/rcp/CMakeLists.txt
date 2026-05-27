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
    ${PROJECT_SOURCE_DIR}/openthread/examples/platforms
    ${PROJECT_SOURCE_DIR}/openthread/src/core
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/oad
    ${TI_SIMPLELINK_SDK_DIR}/kernel/freertos
    ${TI_SIMPLELINK_SDK_DIR}/source

    ${TI_SIMPLELINK_SDK_DIR}/kernel/freertos
    ${PROJECT_SOURCE_DIR}/third_party/freertos/repo/include
    ${PROJECT_SOURCE_DIR}/third_party/freertos/repo/portable/GCC/ARM_CM33_NTZ/non_secure
    ${PROJECT_BINARY_DIR}/src/syscfg

)

add_definitions(-DCC13X2P)

set(COMMON_SOURCES
    #main.c
    rcp.c
    # ---> 3. AGGIUNGI I TUOI SORGENTI DIRETTAMENTE QUI
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/main.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/uapp.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/otstack.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/oad_image_header.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/platform/uart.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/utils/debug.c
    ${PROJECT_SOURCE_DIR}/examples/apps/UAPP/oad/oad.c

)


if(TI_SIMPLELINK_KERNEL STREQUAL "freertos")
    #list(APPEND COMMON_SOURCES freertos_main.c)


else()
    message(FATAL_ERROR "Unsuported TI_SIMPLELINK_KERNEL: ${TI_SIMPLELINK_KERNEL}")
endif()

if(OT_APP_RCP)
    if(OT_RCP)
        include(rcp.cmake)
    else()
        message(FATAL_ERROR "OT_RCP is not enabled")
    endif()
endif()
