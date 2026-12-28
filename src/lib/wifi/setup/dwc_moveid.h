/* dwc_moveid.h: the transfer of the Wi-Fi settings to another DS over DS Download Play: the API move.c drives. */
#ifndef DWCUTIL_DWC_MOVEID_H_
#define DWCUTIL_DWC_MOVEID_H_

#include <nitro.h>

/* the transfer's state (DWCi_MOVGetStatus) */
enum
{
    MOV_STATE_IDLE = 1,
    MOV_STATE_MEASURE_CHANNEL = 2,      /* looks for the least busy channel */
    MOV_STATE_START_PARENT = 3,
    MOV_STATE_WAIT_CHILD = 4,           /* waits for a DS to ask */
    MOV_STATE_CHILD_ASKS = 5,           /* a DS asks for the program */
    MOV_STATE_SEND_PROGRAM = 6,         /* Download Play sends it the program */
    MOV_STATE_CHILD_BOOTED = 7,         /* the program runs there */
    MOV_STATE_WAIT_CONNECT = 8,         /* waits for the program to connect */
    MOV_STATE_LANGUAGE_TAKEN = 9,       /* it has the language */
    MOV_STATE_SEND_SETTINGS = 10,       /* it takes the settings */
    MOV_STATE_SETTINGS_TAKEN = 11,      /* it has them all */
    MOV_STATE_DONE = 12,
    MOV_STATE_CHILD_LEFT = 13,          /* the DS that asked is gone */
    MOV_STATE_UNUSED_14 = 14,           /* the states UNUSED_* are never entered */
    MOV_STATE_UNUSED_15 = 15,
    MOV_STATE_RESET = 16,               /* back to IDLE, then as reset_kind says */
    MOV_STATE_RESET_WAIT = 17,
    MOV_STATE_PROGRAM_CUT_OFF = 18,     /* the download stopped; on to CHILD_ENDED */
    MOV_STATE_UNUSED_19 = 19,
    MOV_STATE_UNUSED_20 = 20,
    MOV_STATE_CHILD_END = 21,           /* the other DS broke off */
    MOV_STATE_CHILD_END_WAIT = 22,
    MOV_STATE_CHILD_ENDED = 23,
    MOV_STATE_CHILD_FAIL = 24,          /* the other DS reports a failure */
    MOV_STATE_CHILD_FAIL_WAIT = 25,
    MOV_STATE_CHILD_FAILED = 26,
    MOV_STATE_ERROR = 27,               /* the connection failed */
    MOV_STATE_ERROR_WAIT = 28,
    MOV_STATE_ERROR_ENDED = 29,
    MOV_STATE_UNUSED_30 = 30,
    MOV_STATE_STUCK = 31,               /* an answer or a wireless state nothing handles; nothing follows it */
    MOV_STATE_CANCEL = 32,              /* this DS ends the transfer */
    MOV_STATE_CANCEL_WAIT = 33,
    MOV_STATE_END = 34,                 /* over; move.c frees the work area */
};

/* the program sent to the other DS: its file, the names shown in its Download Play list, its icon */
typedef struct
{
    char *romPath;
    u16 *title;
    u16 *description;
    char *iconImagePath;
    char *iconPalettePath;
    u32 gameGroupId;
    u8 language;
    u8 padding[3];
} MoverProgram;

/* the transfer's work area, handed to DWCi_MOVInit */
typedef struct
{
    u32 work[30880];
} MoverMemory;

void DWCi_MOVInit(MoverMemory *wm, MoverProgram *md);
int DWCi_MOVFinalize(void);
int DWCi_MOVStopAdmitting(void);
int DWCi_MOVDropChildAndReadmit(void);
int DWCi_MOVStartAdmitChild(void);
int DWCi_MOVStartDownloadandBootChild(void);
void DWCi_MOVFramework(void);
void DWCi_MOVGetStatus(u8 *stt, u8 *change_f);
MBUserInfo *DWCi_GetChildInfo(void);
u8 *DWCi_MOV_GetSentUserData(void);

#endif
