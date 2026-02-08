/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_private.h - Private header file for tb.lib implementation
**
** This header contains internal structures and functions used only
** within the library implementation. It should NOT be included by
** client code.
*/

#ifndef TB_PRIVATE_H
#define TB_PRIVATE_H

#include "include/libraries/tb.h"
#include <exec/lists.h>
#include <exec/nodes.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>
#include <intuition/imageclass.h>
#include <intuition/classes.h>
#include <datatypes/datatypes.h>
#include <utility/tagitem.h>
#include <string.h>

#ifdef DEBUG
#define DEBUG_PRINTF(a) Printf a
#else
#define DEBUG_PRINTF(a) ((void)0)
#endif

/* ======================================================================== */
/* Internal Structures                                                      */
/* ======================================================================== */

/*
** TBImageCacheEntry - Entry in the per-process image cache
*/
struct TBImageCacheEntry
{
    struct Node tice_Node;        /* For linking in cache list */
    STRPTR tice_ImageName;        /* Image name (e.g., "save") */
    struct Screen *tice_Screen;   /* Screen pointer for color remapping */
    ULONG tice_Precision;         /* Color precision */
    ULONG tice_SizeMask;          /* Size mask */
    TBImage *tice_Image;          /* The cached TBImage object */
    ULONG tice_RefCount;          /* Reference count */
};

/*
** TBImage - Internal structure (opaque to clients)
*/
struct TBImage
{
    STRPTR tbi_ImageName;         /* Image name identifier */
    struct Screen *tbi_Screen;    /* Screen for color remapping */
    ULONG tbi_Precision;          /* Color precision */
    ULONG tbi_SizeMask;           /* Which sizes are loaded */
    
    /* BitMaps for each state and size combination */
    /* Indexed as: [size_index][state_index] */
    /* size_index: 0=24, 1=16, 2=32, 3=256 */
    /* state_index: 0=normal, 1=ghosted, 2=hovered, 3=selected */
    struct BitMap *tbi_BitMaps[4][4];  /* NULL if not loaded */
    
    /* BitmapImage BOOPSI objects for each state and size */
    Object *tbi_BitmapImages[4][4];    /* NULL if not created */
    
    /* Reference count for cache sharing */
    ULONG tbi_RefCount;
    
    /* Link node for cache */
    struct Node tbi_CacheNode;
};

/*
** TBImageListEntry - Entry in a TBImageList
*/
struct TBImageListEntry
{
    struct Node tile_Node;         /* For linking in list */
    STRPTR tile_ImageName;        /* Image name (must be allocated) */
    TBImage *tile_Image;           /* Loaded image (NULL if not loaded yet) */
};

/*
** TBImageList - Internal structure (opaque to clients)
*/
struct TBImageList
{
    struct List tbil_Images;      /* List of TBImageListEntry */
    struct Screen *tbil_Screen;    /* Screen for all images */
    ULONG tbil_Precision;         /* Color precision */
    ULONG tbil_SizeMask;           /* Size mask for all images */
};

/* ======================================================================== */
/* Internal Constants                                                       */
/* ======================================================================== */

/* Cache list (per-process) */
extern struct List TBImageCache;

/* Error code storage */
extern LONG TBLastError;

/* Library bases (opened in tb_init.c) */
extern struct IntuitionBase *IntuitionBase;
extern struct GfxBase *GfxBase;
extern struct Library *DataTypesBase;
extern struct Library *UtilityBase;
extern struct DosLibrary *DOSBase;
extern struct Library *SpeedBarBase;
extern struct Library *GadToolsBase;
extern struct Library *BitMapBase;

/* ======================================================================== */
/* Internal Function Prototypes                                             */
/* ======================================================================== */

/* Cache management */
VOID TBInitCache(VOID);
struct TBImageCacheEntry *TBFindCacheEntry(STRPTR imageName,
                                            struct Screen *screen,
                                            ULONG precision,
                                            ULONG sizeMask);
struct TBImageCacheEntry *TBAddCacheEntry(STRPTR imageName,
                                           struct Screen *screen,
                                           ULONG precision,
                                           ULONG sizeMask,
                                           TBImage *image);
VOID TBRemoveCacheEntry(struct TBImageCacheEntry *entry);
VOID TBIncrementRefCount(TBImage *image);
VOID TBDecrementRefCount(TBImage *image);

/* TBIMAGES: assign check */
LONG TBImagesExists(VOID);
LONG TBValidateDirectory(VOID);
LONG TBValidateImageFile(STRPTR imageName, ULONG size, ULONG state);

/* Image loading - NOT NEEDED */
/* Single path: Always create bitmapimage objects via BITMAP_SourceFile */
/* BitMaps are extracted from bitmapimage objects using GetAttr(BITMAP_BitMap) */
/* No separate datatypes loading needed - bitmapimage handles it all */

/* Image scaling */
struct BitMap *TBScaleBitmap(struct BitMap *source, ULONG targetWidth,
                              ULONG targetHeight, struct Screen *screen,
                              ULONG precision);

/* Error handling */
VOID TBSetError(LONG error);
LONG TBGetError(VOID);

/* Utility functions */
STRPTR TBGetImagePath(STRPTR imageName, ULONG size, ULONG state);
ULONG TBGetSizeValue(ULONG sizeFlag);
ULONG TBGetSizeIndex(ULONG sizeFlag);
ULONG TBGetStateIndex(ULONG state);

/* Library initialization (public functions) */
VOID TBInit(VOID);
VOID TBExit(VOID);

#endif /* TB_PRIVATE_H */
