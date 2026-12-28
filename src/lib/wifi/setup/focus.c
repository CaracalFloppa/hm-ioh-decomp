/* focus.c: the Wi-Fi setup utility's focus frame: corner cells drawn around the item the cursor stands on
 * (overlay 6). Library code.
 *
 * DWCi_FOCUSlDisp draws a two-cell frame (left and right ends, CELL_IDX[kind]); DWCi_FOCUSlDisp4 a four-corner
 * one (cells 6-9). The cells come from the bottom screen's cell file (cellInfo.c) and are drawn at priority 1. */
#include <stdbool.h>
#include "focus.h"
#include "cell.h"
#include "cellInfo.h"
#include "heap.h"
#include <nitro.h>

typedef struct FocusWork
{
    void *cell[4];              /* the frame's cells (NULL when none) */
} FocusWork;

static FocusWork *MemFocus;
/* per kind: the cells of a two-cell frame's left and right ends */
static const u8 CELL_IDX[4][2] = { { 10, 11 }, { 4, 5 }, { 2, 3 }, { 12, 13 } };

void DWCi_FOCUSlInit(void)
{
    MemFocus = DWCi_HEAPlAllocEx(sizeof(FocusWork), 4);
}

void DWCi_FOCUSlEnd(void)
{
    DWCi_FOCUSlDelete();
    DWCi_HEAPlFree_((void **)&MemFocus);
}

void DWCi_FOCUSlDisp(int kind, int x0, int x1, int y)
{
    int i;

    DWCi_FOCUSlDelete();
    for (i = 0; i < 2; i++)
    {
        MemFocus->cell[i] = DWCi_CEINlSetExCell(0, CELL_IDX[kind][i], true);
        DWCi_CELLlSetPriority(MemFocus->cell[i], -1, 1);
    }
    DWCi_CELLlSetPosition(MemFocus->cell[0], -1, x0, y);
    DWCi_CELLlSetPosition(MemFocus->cell[1], -1, x1, y);
}

void DWCi_FOCUSlDisp4(int x0, int x1, int y0, int y1)
{
    int idx;
    int i;

    idx = 6;
    DWCi_FOCUSlDelete();
    for (i = 0; i < 4; i++, idx++)
    {
        MemFocus->cell[i] = DWCi_CEINlSetExCell(0, idx, true);
        DWCi_CELLlSetPriority(MemFocus->cell[i], -1, 1);
    }
    DWCi_CELLlSetPosition(MemFocus->cell[0], -1, x0, y0);
    DWCi_CELLlSetPosition(MemFocus->cell[1], -1, x1, y0);
    DWCi_CELLlSetPosition(MemFocus->cell[2], -1, x0, y1);
    DWCi_CELLlSetPosition(MemFocus->cell[3], -1, x1, y1);
}

void DWCi_FOCUSlDelete(void)
{
    int i;

    for (i = 0; i < 4; i++)
    {
        if (MemFocus->cell[i])
        {
            DWCi_CELLlDelete(MemFocus->cell[i]);
            MemFocus->cell[i] = NULL;
        }
    }
}
