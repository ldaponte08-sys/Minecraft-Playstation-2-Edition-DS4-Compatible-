#ifndef LIBDS34USB_H
#define LIBDS34USB_H

#include <tamtypes.h>

#define DS34USB_STATE_DISCONNECTED 0x00
#define DS34USB_STATE_AUTHORIZED   0x01
#define DS34USB_STATE_CONFIGURED   0x02
#define DS34USB_STATE_CONNECTED    0x04
#define DS34USB_STATE_RUNNING      0x08

#ifdef __cplusplus
extern "C" {
#endif

int ds34usb_init(void);
int ds34usb_get_status(int port);
int ds34usb_get_data(int port, u8 *data);
void ds34usb_set_mode(int mode, int lock, int port);
void ds34usb_set_rumble(u8 lrum, u8 rrum, int port);
void ds34usb_reset(void);

#ifdef __cplusplus
}
#endif

#endif