/** @file gnss_nmea_usb.h @brief Receive-only QGNSS diagnostic output from the worker. */
#ifndef QUECAUDIO_GNSS_NMEA_USB_H
#define QUECAUDIO_GNSS_NMEA_USB_H
/* Return 1 if a bounded write was attempted, not a delivery acknowledgement. */
int quecaudio_gnss_nmea_usb_write(const char *sentence);
#endif
