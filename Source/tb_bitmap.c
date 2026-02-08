/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_bitmap.c - BitMap creation from TBImage
**
** This module extracts graphics.library BitMap structures from TBImage objects.
** Single path: BitMaps are extracted from bitmapimage objects using GetAttr(BITMAP_BitMap).
** The bitmapimage objects handle all datatypes loading internally.
**
** The extracted BitMaps can be:
** 1. Used directly with graphics.library functions
** 2. Used with gadtools buttons (though bitmapimage objects work directly too)
*/

#include "tb_private.h"
#include <proto/graphics.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <images/bitmap.h>

/*
** NewBitMapFromTBImage - Create a BitMap from a TBImage
*/
struct BitMap *NewBitMapFromTBImage(TBImage *image, ULONG size,
                                     ULONG state, BOOL copy)
{
    ULONG sizeIndex;
    ULONG stateIndex;
    struct BitMap *sourceBitmap;
    
    TBSetError(TBERR_NOERROR);
    
    if (!image)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    sizeIndex = TBGetSizeIndex(size);
    stateIndex = TBGetStateIndex(state);
    
    if (sizeIndex >= 4 || stateIndex >= 4)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    sourceBitmap = image->tbi_BitMaps[sizeIndex][stateIndex];
    if (!sourceBitmap)
    {
        /* Single path: Extract BitMap from bitmapimage object */
        /* First ensure bitmapimage object exists */
        Object *bitmapImageObj = image->tbi_BitmapImages[sizeIndex][stateIndex];
        if (!bitmapImageObj)
        {
            /* Create bitmapimage object - it will load via datatypes */
            bitmapImageObj = NewBitmapImageFromTBImage(image, size, state, NULL);
            if (!bitmapImageObj)
            {
                return NULL;
            }
            /* Cache the bitmapimage object */
            image->tbi_BitmapImages[sizeIndex][stateIndex] = bitmapImageObj;
        }
        
        /* Extract BitMap from bitmapimage object using GetAttr */
        /* BITMAP_BitMap is OM_GET compatible per bitmap_ic.doc */
        GetAttr(BITMAP_BitMap, bitmapImageObj, (ULONG *)&sourceBitmap);
        if (!sourceBitmap)
        {
            TBSetError(TBERR_INVALIDIMAGE);
            return NULL;
        }
        
        /* Cache the bitmap pointer */
        image->tbi_BitMaps[sizeIndex][stateIndex] = sourceBitmap;
    }
    
    if (copy)
    {
        /* Create a copy of the bitmap */
        /* This is a complex operation requiring allocation of bitplanes */
        /* For now, we don't support copying - clients should use the shared bitmap */
        /* or create their own copy using graphics.library functions */
        TBSetError(TBERR_NOMEM);
        return NULL;
    }
    else
    {
        /* Return pointer to internal bitmap */
        return sourceBitmap;
    }
}

/*
** FreeBitMapFromTBImage - Free a copied BitMap
*/
VOID FreeBitMapFromTBImage(struct BitMap *bitmap)
{
    if (!bitmap)
        return;
    
    /* Free the bitmap and its bitplanes */
    /* Note: This should only be called for bitmaps created with copy=TRUE */
    /* Since we don't currently support copying, this is a no-op for now */
    /* If copying is implemented, use FreeBitMap() from graphics.library */
}
