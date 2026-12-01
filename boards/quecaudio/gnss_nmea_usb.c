/** @file gnss_nmea_usb.c @brief Copy raw GNSS sentences to the existing USB AT port.
 * Diagnostic build only. It does not open UART2, own GNSS, or accept GNSS commands.
 * SDK 1.0.6 copies the buffer into an AT response PDU before this call returns.
 */
#include "gnss_nmea_usb.h"
#include "gnss_fix.h"
#include <string.h>
#ifndef QTH_DEMO_GNSS_USB_NMEA
#define QTH_DEMO_GNSS_USB_NMEA 0
#endif
#if QTH_DEMO_GNSS_USB_NMEA
#include "qosa_at_sio.h"
#endif

int quecaudio_gnss_nmea_usb_write(const char *sentence)
{
#if QTH_DEMO_GNSS_USB_NMEA
    char output[GNSS_LINE_CAP+2u];
    unsigned length=0;
    if (!sentence || sentence[0]!='$') return 0;
    while (length<GNSS_LINE_CAP && sentence[length]) ++length;
    if (length<7 || length>=GNSS_LINE_CAP) return 0;
    memcpy(output,sentence,length);
    output[length++]='\r'; output[length++]='\n';
    qosa_at_sio_dev_write(QOSA_DEV_SIOLIB_USB_AT_PORT,(qosa_uint8_t *)output,(qosa_uint16_t)length);
    return 1;
#else
    (void)sentence;
    return 0;
#endif
}
