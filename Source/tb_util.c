/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_util.c - Utility functions for tb.lib
*/

#include "tb_private.h"
#include <string.h>
#include <proto/exec.h>

/*
** TBGetImagePath - Construct path to an image file
** Returns allocated string that caller must free
*/
STRPTR TBGetImagePath(STRPTR imageName, ULONG size, ULONG state)
{
    STRPTR sizePrefix;
    STRPTR stateSuffix;
    ULONG pathLen;
    STRPTR result;
    
    if (!imageName)
        return NULL;
    
    /* Determine size prefix */
    if (size == TBA_Size16)
    {
        sizePrefix = "list_";
    }
    else
    {
        sizePrefix = "";
    }
    
    /* Determine state suffix */
    switch (state)
    {
        case TB_STATE_NORMAL:
            stateSuffix = "";
            break;
        case TB_STATE_GHOSTED:
            stateSuffix = "_g";
            break;
        case TB_STATE_HOVERED:
            stateSuffix = "_h";
            break;
        case TB_STATE_SELECTED:
            stateSuffix = "_s";
            break;
        default:
            return NULL;
    }
    
    /* Calculate path length: "TBIMAGES:" + sizePrefix + imageName + stateSuffix */
    pathLen = 9UL + (ULONG)strlen(sizePrefix) + (ULONG)strlen(imageName) + (ULONG)strlen(stateSuffix) + 1UL;
    
    result = (STRPTR)AllocMem(pathLen, MEMF_CLEAR);
    if (!result)
    {
        TBSetError(TBERR_NOMEM);
        return NULL;
    }
    
    strcpy(result, "TBIMAGES:");
    strcat(result, sizePrefix);
    strcat(result, imageName);
    strcat(result, stateSuffix);
    
    return result;
}

/*
** TBGetSizeValue - Get pixel dimension for a size flag
*/
ULONG TBGetSizeValue(ULONG sizeFlag)
{
    switch (sizeFlag)
    {
        case TBA_Size24:
            return 24;
        case TBA_Size16:
            return 16;
        case TBA_Size32:
            return 32;
        case TBA_Size256:
            return 256;
        default:
            return 0;
    }
}

/*
** TBGetSizeIndex - Get array index for a size flag
*/
ULONG TBGetSizeIndex(ULONG sizeFlag)
{
    switch (sizeFlag)
    {
        case TBA_Size24:
            return 0;
        case TBA_Size16:
            return 1;
        case TBA_Size32:
            return 2;
        case TBA_Size256:
            return 3;
        default:
            return 0;
    }
}

/*
** TBGetStateIndex - Get array index for a state
*/
ULONG TBGetStateIndex(ULONG state)
{
    switch (state)
    {
        case TB_STATE_NORMAL:
            return 0;
        case TB_STATE_GHOSTED:
            return 1;
        case TB_STATE_HOVERED:
            return 2;
        case TB_STATE_SELECTED:
            return 3;
        default:
            return 0;
    }
}
