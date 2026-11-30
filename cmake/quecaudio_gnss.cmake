# External board application using the SDK native GNSS partition and APIs.
foreach(feature QCM_GNSS_FUNC QCM_UTILS_XMODEM_FUNC QCM_QURL_FUNC QCM_QURL_HTTP_FUNC QCM_NTP_FUNC)
    if(NOT CONFIG_${feature})
        message(FATAL_ERROR "QuecAudio GNSS requires CONFIG_${feature}=y; check the demo's menuconfig/.config")
    endif()
endforeach()
if(NOT TARGET ap_application)
    message(FATAL_ERROR "QuecAudio GNSS requires the EC718 application link target")
endif()
# The SDK owns the independent GNSS partition and includes it in its native package.
target_sources(${target} PRIVATE boards/quecaudio/net_led.c boards/quecaudio/gnss_fix.c
    boards/quecaudio/gnss_service.c boards/quecaudio/gnss_nmea_usb.c)
target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/boards/quecaudio")
# Set OFF for a release without raw NMEA on the AT channel.
option(QUECAUDIO_GNSS_USB_NMEA "Forward raw NMEA to USB AT for QGNSS diagnostics" ON)
option(QUECAUDIO_GNSS_BACKUP_POWER "Keep native GNSS backup power and clock enabled" ON)
target_compile_definitions(${target} PRIVATE QTH_DEMO_QUECAUDIO=1
    QTH_DEMO_GNSS_USB_NMEA=$<BOOL:${QUECAUDIO_GNSS_USB_NMEA}>
    QTH_DEMO_GNSS_BACKUP_POWER=$<BOOL:${QUECAUDIO_GNSS_BACKUP_POWER}>)
target_include_directories(${target} PRIVATE "${SOURCE_TOP_DIR}/qos_components/system/at")
