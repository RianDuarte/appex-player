#pragma once
#ifdef __cplusplus
extern "C" {
#endif

#ifndef CTL_CODE
#define CTL_CODE(DeviceType, Function, Method, Access) (((DeviceType)<<16)|((Access)<<14)|((Function)<<2)|(Method))
#endif
#ifndef FILE_DEVICE_UNKNOWN
#define FILE_DEVICE_UNKNOWN 0x00000022
#endif
#ifndef METHOD_BUFFERED
#define METHOD_BUFFERED 0
#endif
#ifndef FILE_ANY_ACCESS
#define FILE_ANY_ACCESS 0
#endif

#define IOCTL_APPEX_BUILD_IDENTITY CTL_CODE(FILE_DEVICE_UNKNOWN, 0x904, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_BUILD_PHASE "BOOTFAST-5E-BUILD-ID-PROVENANCE1"
#define APPEX_BUILD_ID_MAJOR 0
#define APPEX_BUILD_ID_MINOR 1
#define APPEX_BUILD_ID_PATCH 0

#ifndef APPEX_GIT_HEAD
#define APPEX_GIT_HEAD "unknown"
#endif

typedef struct _APPEX_BUILD_IDENTITY {
    unsigned int Version;
    unsigned int Size;
    unsigned int BuildIdMajor;
    unsigned int BuildIdMinor;
    unsigned int BuildIdPatch;
    char PhaseName[64];
    char BuildDate[32];
    char BuildTime[32];
    char GitHeadShort[48];
    unsigned int RuntimeAllowed;
    unsigned int FinalHardBlock;
    unsigned int Reserved0;
    unsigned int Reserved1;
} APPEX_BUILD_IDENTITY;

typedef APPEX_BUILD_IDENTITY* PAPPEX_BUILD_IDENTITY;

#ifdef __cplusplus
}
#endif
