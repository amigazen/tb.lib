/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_cache.c - Per-process cache management for tb.lib
*/

#include "tb_private.h"
#include <string.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/alib.h>

/* Global cache list */
struct List TBImageCache = {0};

/*
** TBInitCache - Initialize the cache (called once at library init)
*/
VOID TBInitCache(VOID)
{
    if (TBImageCache.lh_Head == NULL)
    {
        NewList(&TBImageCache);
    }
}

/*
** TBFindCacheEntry - Find a cache entry by key
*/
struct TBImageCacheEntry *TBFindCacheEntry(STRPTR imageName,
                                            struct Screen *screen,
                                            ULONG precision,
                                            ULONG sizeMask)
{
    struct TBImageCacheEntry *entry;
    struct Node *node;
    
    if (!imageName)
        return NULL;
    
    /* Ensure cache is initialized */
    if (TBImageCache.lh_Head == NULL)
    {
        return NULL;
    }
    
    node = TBImageCache.lh_Head;
    while (node->ln_Succ != NULL)
    {
        entry = (struct TBImageCacheEntry *)node;
        
        if (entry && entry->tice_ImageName &&
            entry->tice_Screen == screen &&
            entry->tice_Precision == precision &&
            entry->tice_SizeMask == sizeMask &&
            strcmp(entry->tice_ImageName, imageName) == 0)
        {
            return entry;
        }
        
        node = node->ln_Succ;
    }
    
    return NULL;
}

/*
** TBAddCacheEntry - Add an entry to the cache
*/
struct TBImageCacheEntry *TBAddCacheEntry(STRPTR imageName,
                                           struct Screen *screen,
                                           ULONG precision,
                                           ULONG sizeMask,
                                           TBImage *image)
{
    struct TBImageCacheEntry *entry;
    
    if (!imageName || !image)
        return NULL;
    
    /* Ensure cache is initialized */
    if (TBImageCache.lh_Head == NULL)
    {
        TBInitCache();
    }
    
    entry = (struct TBImageCacheEntry *)
        AllocMem(sizeof(struct TBImageCacheEntry), MEMF_CLEAR);
    if (!entry)
    {
        TBSetError(TBERR_NOMEM);
        return NULL;
    }
    
    /* Store a copy of the name so the cache key is stable (caller may overwrite their buffer) */
    entry->tice_ImageName = (STRPTR)AllocMem((ULONG)(strlen(imageName) + 1), MEMF_CLEAR);
    if (!entry->tice_ImageName)
    {
        FreeMem(entry, sizeof(struct TBImageCacheEntry));
        TBSetError(TBERR_NOMEM);
        return NULL;
    }
    strcpy(entry->tice_ImageName, imageName);
    entry->tice_Screen = screen;
    entry->tice_Precision = precision;
    entry->tice_SizeMask = sizeMask;
    entry->tice_Image = image;
    entry->tice_RefCount = 1;
    
    AddTail(&TBImageCache, (struct Node *)entry);
    
    return entry;
}

/*
** TBRemoveCacheEntry - Remove an entry from the cache
*/
VOID TBRemoveCacheEntry(struct TBImageCacheEntry *entry)
{
    if (entry)
    {
        Remove((struct Node *)entry);
        if (entry->tice_ImageName)
        {
            FreeMem(entry->tice_ImageName, (ULONG)(strlen(entry->tice_ImageName) + 1));
        }
        FreeMem(entry, sizeof(struct TBImageCacheEntry));
    }
}

/*
** TBIncrementRefCount - Increment reference count for a cached image
*/
VOID TBIncrementRefCount(TBImage *image)
{
    if (image)
    {
        image->tbi_RefCount++;
    }
}

/*
** TBDecrementRefCount - Decrement reference count for a cached image
*/
VOID TBDecrementRefCount(TBImage *image)
{
    if (image && image->tbi_RefCount > 0)
    {
        image->tbi_RefCount--;
    }
}
