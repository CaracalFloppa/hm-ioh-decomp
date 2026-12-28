/* dwc_mov_session.h: the wireless helper's session configuration (NitroSDK's wireless_shared wh_config.h as DWC's
 * copy has it): two children, 68 bytes shared per machine. The macro names are the SDK's with its WH_ prefix
 * renamed DWCi_MOV_WH_, as every WH_ name in the file is (the trace texts keep the renamed words:
 * "DWCi_MOV_WH_StepDataSharing"). */
#ifndef DWC_MOV_SESSION_H_
#define DWC_MOV_SESSION_H_

#define DWCi_MOV_WH_CHILD_MAX       2       /* children a parent takes */
#define DWCi_MOV_WH_DS_DATA_SIZE    68      /* bytes each machine shares a frame */
#define DWCi_MOV_WH_DS_PORT         13      /* the data-sharing / key-sharing port */
#define DWCi_MOV_WH_DATA_PORT       14      /* the plain MP data port */
#define DWCi_MOV_WH_DATA_PRIO       WM_PRIORITY_NORMAL
#define DWCi_MOV_WH_MP_FREQUENCY    1
#define DWCi_MOV_WH_DMA_NO          2

#define DWCi_MOV_WH_PARENT_MAX_SIZE (DWCi_MOV_WH_DS_DATA_SIZE * (1 + DWCi_MOV_WH_CHILD_MAX) + WM_DS_HEADER_SIZE)
#define DWCi_MOV_WH_CHILD_MAX_SIZE  DWCi_MOV_WH_DS_DATA_SIZE

/* channel measuring: carrier sense or energy detection, the energy threshold and the time per channel (ms) */
#define DWCi_MOV_WH_MEASURE_TIME            30
#define DWCi_MOV_WH_MEASURE_CS_OR_ED        3
#define DWCi_MOV_WH_MEASURE_ED_THRESHOLD    17

#endif
