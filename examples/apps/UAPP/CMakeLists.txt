add_library(uapp_lib STATIC
    main.c
    uapp.c
    otstack.c
    platform/uart.c
)



target_compile_options(uapp_lib PRIVATE 
    -mcpu=cortex-m33 
    -mthumb 
    -mfloat-abi=hard 
    -mfpu=fpv5-sp-d16
    -ffunction-sections 
    -fdata-sections
)

target_compile_definitions(uapp_lib PRIVATE 
    DEVICE_FAMILY_CC13X4      
    CC13X4                    
)


target_link_options(uapp_lib PUBLIC 
    ${CPU_FLAGS}
)
target_include_directories(uapp_lib PUBLIC
    ${COMMON_INCLUDES}
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/third_party/ti_simplelink_sdk/repo_cc13xx_cc26xx/source/ti/posix/gcc
    ${PROJECT_SOURCE_DIR}/third_party/ti_simplelink_sdk/repo_cc13xx_cc26xx/source/ti/posix/freertos
    ${PROJECT_BINARY_DIR}/src/syscfg
    ${PROJECT_SOURCE_DIR}/openthread/examples/platforms
    ${PROJECT_SOURCE_DIR}/src
    ${TI_SIMPLELINK_SDK_DIR}/source
    ${TI_SIMPLELINK_SDK_DIR}/kernel/freertos
    ${PROJECT_SOURCE_DIR}/third_party/freertos/repo/include
    ${PROJECT_SOURCE_DIR}/third_party/freertos/repo/portable/GCC/ARM_CM33_NTZ/non_secure
    ${PROJECT_BINARY_DIR}/src/syscfg

)

target_link_libraries(uapp_lib PUBLIC
    ot-config
)
add_dependencies(uapp_lib openthread-cc13xx_cc26xx)
