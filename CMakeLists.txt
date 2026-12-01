if(DEFINED ENV{UNIRTOS_APP_TARGET_NAME})
    set(target $ENV{UNIRTOS_APP_TARGET_NAME})
else()
    get_filename_component(target ${CMAKE_CURRENT_SOURCE_DIR} NAME)
endif()
if(NOT TARGET unirtos-quecthing)
    message(FATAL_ERROR "QuecThing component missing: run unirtos-cli env-setup from the demo directory")
endif()
add_library(${target} STATIC src/quecthing_app.c src/quecthing_settings.c src/sensor_sim.c)
# Rebuild the demo when a local product configuration is added or removed.
file(GLOB local_config_header CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config/quecthing_config.local.h")
if(local_config_header)
    target_compile_definitions(${target} PRIVATE QTH_DEMO_HAS_PRODUCT_CONFIG)
endif()
add_apps_libraries($<TARGET_FILE:${target}>)
set_target_properties(${target} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${out_unir_lib_dir})
target_include_directories(${target} PRIVATE ${SOURCE_TOP_DIR} ${SOURCE_SYS_DEBUG_DIR}
    ${SOURCE_SYS_OS_DIR} ${SOURCE_COMPONENTS_PUBLIC_INC} "${SOURCE_TOP_DIR}/qos_applications/app_init" "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/config")
target_link_libraries(${target} PRIVATE unirtos-quecthing)
if(CONFIG_QOSA_LINK_SYSTEM_LIBRARIES_FUNC)
    target_link_libraries(${target} PRIVATE system_os)
endif()

if("${build_project}" STREQUAL "EG800ZCN_LG")
    # The pinned SDK rewrites its tracked secure-pack input even for unsigned packages.
    if(CMAKE_HOST_WIN32 AND SECURE_JSON AND NOT SECBOOT_SIGN)
        execute_process(
            COMMAND "${Python_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/restore_pack_input.py"
                    "${SOURCE_TOP_DIR}" "${SECURE_JSON}" "${UNIRTOS_BUILD_OUT}" "${BINARY_BIN_DIR}"
            COMMAND_ERROR_IS_FATAL ANY)
    endif()
    include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/quecaudio_gnss.cmake)
endif()
