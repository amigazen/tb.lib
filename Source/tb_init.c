/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_init.c - Library initialization
*/

#include "tb_private.h"
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/datatypes.h>
#include <proto/utility.h>
#include <proto/speedbar.h>
#include <proto/gadtools.h>
#include <proto/bitmap.h>

/* Library bases that are defined in proto files - we just reference them */
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct Library *DataTypesBase;
extern struct Library *UtilityBase;
extern struct DosLibrary *DOSBase;
extern struct Library *GadToolsBase;

/* Library bases that are NOT in proto files - we define them here */
struct Library *SpeedBarBase;
struct Library *BitMapBase;

/*
** TBInit - Initialize library
** This function opens required libraries and initializes the cache.
** It is safe to call multiple times. For a static library, you may
** want to call this explicitly, or it can be called automatically
** on first use of library functions.
*/
VOID TBInit(VOID)
{
    /* Open required libraries */
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    DataTypesBase = OpenLibrary("datatypes.library", 45);
    UtilityBase = OpenLibrary("utility.library", 39);
    DOSBase = (struct DosLibrary *)OpenLibrary("dos.library", 0);
    /* Open speedbar.gadget library - required for speedbar gadget class */
    /* Note: This library must be present in LIBS:gadgets/ directory */
    /* Try gadgets/speedbar.gadget first (standard location), then speedbar.gadget as fallback */
    SpeedBarBase = OpenLibrary("gadgets/speedbar.gadget", 0);
    if (!SpeedBarBase)
    {
        LONG ioErr;
        BPTR lock;
        
        ioErr = IoErr();
    }
    GadToolsBase = OpenLibrary("gadtools.library", 36);
    BitMapBase = OpenLibrary("images/bitmap.image", 40);
    if (!BitMapBase)
    {
        Printf("WARNING: TBInit: Failed to open images/bitmap.image (error: %ld)\n", IoErr());
    }
    
    /* Initialize cache */
    TBInitCache();
}

/*
** TBExit - Cleanup library
** This function closes libraries and cleans up the cache.
** Call this when you're done using the library, or it will
** be cleaned up automatically on program exit.
*/
VOID TBExit(VOID)
{
    struct TBImageCacheEntry *entry;
    struct Node *node;
    TBImage *image;
    
    /* Clean up cache */
    /* Dispose images one at a time - DisposeTBImage will remove entries from cache */
    /* Check if cache is initialized and has entries */
    /* Use a safe iteration pattern that handles list modification */
    if (TBImageCache.lh_Head != NULL)
    {
        while (TBImageCache.lh_Head->ln_Succ != NULL)
        {
            struct Node *next;
            
            /* NDK free_speedbar_list style: first entry is lh_Head */
            node = TBImageCache.lh_Head;
            entry = (struct TBImageCacheEntry *)node;
            
            if (entry && entry->tice_Image)
            {
                /* Save image pointer before entry is freed */
                image = entry->tice_Image;
                /* DisposeTBImage will remove the cache entry and free it */
                /* This modifies the list, so we loop from the start again */
                DisposeTBImage(image);
            }
            else
            {
                /* Entry exists but has no image - remove and free manually */
                if (entry)
                {
                    next = node->ln_Succ;
                    Remove((struct Node *)entry);
                    FreeMem(entry, sizeof(struct TBImageCacheEntry));
                    /* Continue with next node */
                    node = next;
                }
                else
                {
                    /* Invalid entry - break to avoid infinite loop */
                    break;
                }
            }
        }
    }
    
    /* Close libraries */
    if (BitMapBase)
        CloseLibrary(BitMapBase);
    if (GadToolsBase)
        CloseLibrary(GadToolsBase);
    if (SpeedBarBase)
        CloseLibrary(SpeedBarBase);
    if (DOSBase)
        CloseLibrary((struct Library *)DOSBase);
    if (UtilityBase)
        CloseLibrary(UtilityBase);
    if (DataTypesBase)
        CloseLibrary(DataTypesBase);
    if (GfxBase)
        CloseLibrary((struct Library *)GfxBase);
    if (IntuitionBase)
        CloseLibrary((struct Library *)IntuitionBase);
}
