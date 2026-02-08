/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_image.c - TBImage object management
*/

#include "tb_private.h"
#include <string.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/datatypes.h>
#include <proto/utility.h>
#include <proto/exec.h>
#include <proto/dos.h>

/*
** NewTBImage - Create a new TBImage object
*/
TBImage *NewTBImage(STRPTR imageName, struct Screen *screen,
                    ULONG precision, struct TagItem *tagList)
{
    TBImage *image;
    struct TBImageCacheEntry *cacheEntry;
    ULONG sizeMask;
    struct TagItem *foundTag;
    struct Screen *actualScreen;
    BOOL ownScreen;
    
    /* Initialize error */
    TBSetError(TBERR_NOERROR);
    
    /* Auto-initialize library if needed */
    if (!IntuitionBase)
    {
        TBInit();
        if (!IntuitionBase)
        {
            TBSetError(TBERR_NOMEM);
            return NULL;
        }
    }
    
    /* Validate inputs */
    if (!imageName)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    /* Validate TBIMAGES: assign */
    if (TBImagesExists() != TBERR_NOERROR)
    {
        return NULL;
    }
    
    /* Get size mask from tag list */
    sizeMask = TBA_Size24 | TBA_Size16;  /* Default */
    if (tagList)
    {
        foundTag = FindTagItem(TBA_SizeMask, tagList);
        if (foundTag)
        {
            sizeMask = foundTag->ti_Data;
        }
    }
    
    /* Handle screen pointer */
    if (screen)
    {
        actualScreen = screen;
    }
    else
    {
        /* Get default public screen pointer - we don't need to lock it */
        /* since we're not opening windows, just using it for color remapping */
        actualScreen = LockPubScreen(NULL);
        if (!actualScreen)
        {
            TBSetError(TBERR_INVALIDSCREEN);
            return NULL;
        }
        /* Unlock immediately - we just needed the pointer */
        UnlockPubScreen(NULL, actualScreen);
    }
    
    /* Check cache first */
    cacheEntry = TBFindCacheEntry(imageName, actualScreen, precision, sizeMask);
    if (cacheEntry)
    {
        /* Found in cache - increment refcount and return */
        Printf("DEBUG: NewTBImage: Found '%s' in cache (refcount now: %lu)\n", 
               imageName, cacheEntry->tice_Image->tbi_RefCount + 1);
        TBIncrementRefCount(cacheEntry->tice_Image);
        return cacheEntry->tice_Image;
    }
    
    /* Not in cache - create new image */
    Printf("DEBUG: NewTBImage: Creating new TBImage for '%s' (sizeMask=0x%lx, precision=%lu)\n",
           imageName, sizeMask, precision);
    image = (TBImage *)AllocMem(sizeof(TBImage), MEMF_CLEAR);
    if (!image)
    {
        TBSetError(TBERR_NOMEM);
        Printf("ERROR: NewTBImage: Failed to allocate TBImage structure for '%s'\n", imageName);
        return NULL;
    }
    
    /* Store a copy of the name so it stays valid if the caller reuses their buffer */
    image->tbi_ImageName = (STRPTR)AllocMem((ULONG)(strlen(imageName) + 1), MEMF_CLEAR);
    if (!image->tbi_ImageName)
    {
        FreeMem(image, sizeof(TBImage));
        TBSetError(TBERR_NOMEM);
        return NULL;
    }
    strcpy(image->tbi_ImageName, imageName);
    image->tbi_Screen = actualScreen;
    image->tbi_Precision = precision;
    image->tbi_SizeMask = sizeMask;
    image->tbi_RefCount = 1;
    
    /* Images are loaded lazily when first accessed via NewBitMapFromTBImage() */
    /* or NewBitmapImageFromTBImage(). They are 32-color PNG files. */
    /* Single path: Always create bitmapimage objects via BITMAP_SourceFile. */
    /* bitmapimage handles datatypes loading internally. */
    /* For direct BitMap access, extract via GetAttr(BITMAP_BitMap) from bitmapimage object. */
    
    /* Add to cache */
    TBAddCacheEntry(imageName, actualScreen, precision, sizeMask, image);
    Printf("DEBUG: NewTBImage: Successfully created and cached TBImage for '%s'\n", imageName);
    
    return image;
}

/*
** DisposeTBImage - Dispose a TBImage object
*/
VOID DisposeTBImage(TBImage *image)
{
    ULONG i, j;
    BOOL alreadyDisposed;
    
    if (!image)
        return;
    
    /* Check if already disposed - if refcount is at sentinel value, we're disposing */
    /* or if image name is NULL and refcount is 0, already disposed */
    if (image->tbi_RefCount == (ULONG)~0)
    {
        return;  /* Currently disposing or already disposed */
    }
    
    /* Decrement reference count */
    TBDecrementRefCount(image);
    
    /* Only free if refcount reaches zero */
    if (image->tbi_RefCount > 0)
        return;
    
    /* Mark as disposing to prevent re-entry */
    image->tbi_RefCount = (ULONG)~0;
    
    /* BitMaps are owned by bitmapimage objects, so we don't free them separately */
    /* Just clear the pointers */
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 4; j++)
        {
            image->tbi_BitMaps[i][j] = NULL;
        }
    }
    
    /* Dispose all BitmapImage objects */
    /* Set pointers to NULL after disposing to prevent double-disposal */
    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 4; j++)
        {
            if (image->tbi_BitmapImages[i][j])
            {
                DisposeObject(image->tbi_BitmapImages[i][j]);
                image->tbi_BitmapImages[i][j] = NULL;
            }
        }
    }
    
    /* No need to unlock screen - we never locked it */
    
    /* Remove from cache - find and remove the cache entry that points to this image */
    /* Only access cache if it's been initialized */
    if (TBImageCache.lh_Head != NULL)
    {
        struct TBImageCacheEntry *entry;
        struct Node *node;
        struct Node *next;
        
        node = TBImageCache.lh_Head;
        while (node->ln_Succ != NULL)
        {
            next = node->ln_Succ;
            entry = (struct TBImageCacheEntry *)node;
            if (entry && entry->tice_Image == image)
            {
                /* Found the cache entry - remove and free it */
                Remove((struct Node *)entry);
                /* Clear the pointer in the entry before freeing to prevent reuse */
                entry->tice_Image = NULL;
                FreeMem(entry, sizeof(struct TBImageCacheEntry));
                break;
            }
            node = next;
        }
    }
    
    /* Free the name copy we allocated in NewTBImage */
    if (image->tbi_ImageName)
    {
        FreeMem(image->tbi_ImageName, (ULONG)(strlen(image->tbi_ImageName) + 1));
        image->tbi_ImageName = NULL;
    }
    
    FreeMem(image, sizeof(TBImage));
}

/*
** GetTBImageName - Get the image name of a TBImage
*/
STRPTR GetTBImageName(TBImage *image)
{
    if (!image)
        return NULL;
    
    return image->tbi_ImageName;
}
