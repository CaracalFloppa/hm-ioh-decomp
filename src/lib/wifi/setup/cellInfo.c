/* cellInfo.c: the Wi-Fi setup utility's cell data: per screen, a loaded cell file whose entries give OBJ
 * attributes, set into one OBJ or a whole cell (overlay 6). Library code.
 *
 * The game's link dropped DWCi_CEINlGetObjCount.
 *
 * A cell file starts with one SELLINFO per entry: its OBJ count and the offset (from the file's start) of its
 * OAMATTRs, the first three halfwords of each OBJ's attributes. */
#include <stdbool.h>
#include "cellInfo.h"
#include "archive.h"
#include "cell.h"
#include "obj.h"
#include <nitro.h>

typedef struct tagOAMATTR
{
    u16 attr0;
    u16 attr1;
    u16 attr2;
} OAMATTR;

typedef struct tagSELLINFO
{
    u16 num;                    /* the entry's OBJ count */
    u16 attr;
    u32 offset;                 /* where its OAMATTRs start, from the file's start */
} SELLINFO;

static void *File[2];           /* per screen: the loaded cell file */

void DWCi_CEINlRead(int lcd, char *file)
{
    u32 size;

    File[lcd] = DWCi_ARClReadEx(file, &size, 4);
}

void DWCi_CEINlRelease(int lcd)
{
    DWCi_ARClRelease(File[lcd]);
    File[lcd] = NULL;
}

int DWCi_CEINlGetObjCount(int lcd, int idx)
{
    return ((SELLINFO *)File[lcd])[idx].num;
}

void DWCi_CEINlSet(int lcd, int idx, GXOamAttr *obj)
{
    SELLINFO *info;
    OAMATTR *attr;
    GXOamAttr oam;
    int num;
    int i;

    info = (SELLINFO *)File[lcd];
    num = info[idx].num;
    attr = (OAMATTR *)((u8 *)info + info[idx].offset);
    MI_CpuClear32(&oam, sizeof(oam));
    for (i = 0; i < num; i++)
    {
        MI_CpuCopy16(attr, &oam, sizeof(OAMATTR));
        MI_CpuCopy32(&oam, obj, sizeof(GXOamAttr));
        attr++;
        obj++;
    }
}

GXOamAttr *DWCi_CEINlSetExObj(int lcd, int idx)
{
    GXOamAttr *obj;

    obj = DWCi_OBJlFormGx(lcd);
    DWCi_CEINlSet(lcd, idx, obj);
    return obj;
}

void *DWCi_CEINlSetExCell(int lcd, int idx, bool head)
{
    void *cell;
    GXOamAttr *obj;

    cell = DWCi_CELLlForm(lcd, ((SELLINFO *)File[lcd])[idx].num, head);
    obj = DWCi_CELLlGetObj(cell, 0);
    DWCi_CEINlSet(lcd, idx, obj);
    return cell;
}
