#include "libds34usb.h"
#include <kernel.h>
#include <sifrpc.h>
#include <string.h>

#define DS34USB_IRX_RPC_ID 0x1337D54
#define CMD_GET_DATA   1
#define CMD_SET_MODE   2
#define CMD_SET_RUMBLE 3

static SifRpcClientData_t cd __attribute__((aligned(64)));
static u32 rpc_args[16] __attribute__((aligned(64)));
static u32 rpc_ret[16] __attribute__((aligned(64)));
static int s_inited = 0;

int ds34usb_init(void) {
    if (s_inited && cd.server != NULL) return 1;
    memset(&cd, 0, sizeof(cd));
    for (int i = 0; i < 100; i++) {
        if (SifBindRpc(&cd, DS34USB_IRX_RPC_ID, 0) < 0) return 0;
        if (cd.server != NULL) {
            s_inited = 1;
            return 1;
        }
        nopdelay();
    }
    return 0;
}

int ds34usb_get_status(int port) {
    if (!s_inited && !ds34usb_init()) return 0;
    rpc_args[0] = (u32)port;
    if (SifCallRpc(&cd, CMD_GET_DATA, 0, rpc_args, 16, rpc_ret, 64, NULL, NULL) < 0) return 0;
    return (int)rpc_ret[6];
}

int ds34usb_get_data(int port, u8 *data) {
    if (!s_inited && !ds34usb_init()) return 0;
    rpc_args[0] = (u32)port;
    if (SifCallRpc(&cd, CMD_GET_DATA, 0, rpc_args, 16, rpc_ret, 64, NULL, NULL) < 0) return 0;
    if (rpc_ret[0] >= 18 && data != NULL) {
        memcpy(data, &rpc_ret[1], 18);
        return 18;
    }
    return 0;
}

void ds34usb_set_mode(int mode, int lock, int port) {
    if (!s_inited && !ds34usb_init()) return;
    rpc_args[0] = (u32)mode;
    rpc_args[1] = (u32)lock;
    rpc_args[2] = (u32)port;
    SifCallRpc(&cd, CMD_SET_MODE, 0, rpc_args, 16, rpc_ret, 16, NULL, NULL);
}

void ds34usb_set_rumble(u8 lrum, u8 rrum, int port) {
    if (!s_inited && !ds34usb_init()) return;
    rpc_args[0] = (u32)lrum;
    rpc_args[1] = (u32)rrum;
    rpc_args[2] = (u32)port;
    SifCallRpc(&cd, CMD_SET_RUMBLE, 0, rpc_args, 16, rpc_ret, 16, NULL, NULL);
}

void ds34usb_reset(void) {
    s_inited = 0;
    memset(&cd, 0, sizeof(cd));
}