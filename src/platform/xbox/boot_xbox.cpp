
#include "platform/boot.h"
#include <hal/xbox.h>
#include <nxdk/mount.h>
#include <windows.h>
#include <cstdio>

void platformBoot() {
    if (!nxIsDriveMounted('E') && !nxMountDrive('E', "\\Device\\Harddisk0\\Partition1\\")) printf("boot: no hard disk\n");
}
void platformSetupCallbacks(void (*)(), void (*)(), void (*)()) {}
void platformDetect(int*, int*) {}
void platformKeepAwake() {}
bool platformStorageReady(const char*) { return true; }
void platformExit() { XReboot(); }
