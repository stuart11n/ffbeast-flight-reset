#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// build with: cl.exe /O2 reset-ffb.c

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "hid.lib")

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Usage: reset-ffb flightstick|yoke|collective|rudders|wheel\n");
        return 1;
    }

    char* target = argv[1];
    unsigned short VENDOR_ID = 0x045B;
    unsigned short PRODUCT_ID = 0x0000;

    // Map targets to Product IDs matching the Python logic
    if (strcmp(target, "flightstick") == 0 || strcmp(target, "fs") == 0 || 
        strcmp(target, "js") == 0 || strcmp(target, "joystick") == 0) {
        PRODUCT_ID = 0x58F9;
    } else if (strcmp(target, "yoke") == 0 || strcmp(target, "y") == 0) {
        PRODUCT_ID = 0x58F9;
    } else if (strcmp(target, "collective") == 0 || strcmp(target, "c") == 0) {
        PRODUCT_ID = 0x55F1;
    } else if (strcmp(target, "rudders") == 0 || strcmp(target, "r") == 0) {
        PRODUCT_ID = 0x5968;
    } else if (strcmp(target, "wheel") == 0 || strcmp(target, "w") == 0) {
        PRODUCT_ID = 0x0000;
    }

    printf("resetting %s (0x%04X)\n", target, PRODUCT_ID);

    unsigned char payload[65] = {0};
    payload[0] = 0xA3;
    payload[1] = 0x01;

    GUID hidGuid;
    HidD_GetHidGuid(&hidGuid);

    HDEVINFO deviceInfoSet = SetupDiGetClassDevs(&hidGuid, NULL, NULL, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (deviceInfoSet == INVALID_HANDLE_VALUE) {
        printf("Failed to get device info set.\n");
        return -1;
    }

    SP_DEVICE_INTERFACE_DATA interfaceData;
    interfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
    DWORD index = 0;
    int found = 0;

    while (SetupDiEnumDeviceInterfaces(deviceInfoSet, NULL, &hidGuid, index, &interfaceData)) {
        index++;

        DWORD detailSize = 0;
        SetupDiGetDeviceInterfaceDetail(deviceInfoSet, &interfaceData, NULL, 0, &detailSize, NULL);

        PSP_DEVICE_INTERFACE_DETAIL_DATA detailData = (PSP_DEVICE_INTERFACE_DETAIL_DATA)malloc(detailSize);
        detailData->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);

        if (SetupDiGetDeviceInterfaceDetail(deviceInfoSet, &interfaceData, detailData, detailSize, NULL, NULL)) {
            
            // Normalize path to lowercase to safely isolate interface 0
            char pathLower[512];
            strncpy(pathLower, detailData->DevicePath, sizeof(pathLower) - 1);
            pathLower[sizeof(pathLower) - 1] = '\0';
            for (int i = 0; pathLower[i]; i++) {
                pathLower[i] = (char)tolower((unsigned char)pathLower[i]);
            }

            // Windows encodes multi-interface HID paths with "&mi_XX". 
            // If an interface marker exists but isn't 00, skip it to match's interface_num == 0 check.
            if (strstr(pathLower, "&mi_") && !strstr(pathLower, "&mi_00")) {
                free(detailData);
                continue;
            }

            HANDLE hDevice = CreateFile(detailData->DevicePath, GENERIC_WRITE | GENERIC_READ, 
                                        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, 
                                        OPEN_EXISTING, 0, NULL);

            if (hDevice != INVALID_HANDLE_VALUE) {
                HIDD_ATTRIBUTES attrs;
                attrs.Size = sizeof(HIDD_ATTRIBUTES);

                if (HidD_GetAttributes(hDevice, &attrs)) {
                    if (attrs.VendorID == VENDOR_ID && attrs.ProductID == PRODUCT_ID) {
                        found = 1;
                        DWORD bytesWritten = 0;
                        
                        if (WriteFile(hDevice, payload, sizeof(payload), &bytesWritten, NULL)) {
                            printf("done.\n");
                        } else {
                            printf("failed: Windows Error %lu\n", GetLastError());
                        }
                    }
                }
                CloseHandle(hDevice);
            }
        }
        free(detailData);
    }

    SetupDiDestroyDeviceInfoList(deviceInfoSet);

    if (!found) {
        printf("no FFBeast devices found. Check connection.\n");
        return -1;
    }

    return 0;
}