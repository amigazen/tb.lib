/*
** tb.h - Public header file for tb.lib
**
** tb.lib - Amiga Image Storage System (AISS) image toolkit
** Static link library for AmigaOS 3.x using SAS/C
**
** Copyright (c) 2026 amigazen project
** SPDX-License-Identifier: BSD-2-Clause
**
** This library provides an easy-to-use API for working with AISS images
** to make graphics.library BitMaps, bitmapimage class, speedbar gadgets,
** and GadTools buttons.
*/

#ifndef TB_H
#define TB_H

#include <exec/types.h>
#include <exec/lists.h>
#include <graphics/view.h>
#include <intuition/intuition.h>
#include <intuition/classes.h>
#include <utility/tagitem.h>

/* Forward declarations for opaque types */
typedef struct TBImage TBImage;
typedef struct TBImageList TBImageList;

/* ======================================================================== */
/* Constants                                                                */
/* ======================================================================== */

/* Size flags for TBA_SizeMask */
#define TBA_Size24    (1UL << 0)  /* 24x24 pixel images */
#define TBA_Size16    (1UL << 1)  /* 16x16 pixel images */
#define TBA_Size32    (1UL << 2)  /* 32x32 pixel images (future expansion) */
#define TBA_Size256   (1UL << 3)  /* 256x256 pixel images (future expansion) */

/* Tag items for NewTBImage and NewTBImageList */
#define TBA_SizeMask      (TAG_USER + 1)  /* ULONG - Bit mask for sizes */
#define TBA_ImageNames    (TAG_USER + 2)  /* STRPTR * - NULL-terminated array */

/* Image state constants */
#define TB_STATE_NORMAL    0
#define TB_STATE_GHOSTED   1
#define TB_STATE_HOVERED   2
#define TB_STATE_SELECTED  3

/* Error codes (negative values, Amiga error convention) */
#define TBERR_NOERROR          0
#define TBERR_NOMEM          -1
#define TBERR_ASSIGNNOTFOUND  -2
#define TBERR_DIRECTORYEMPTY  -3
#define TBERR_DIRECTORYINVALID -4
#define TBERR_FILENOTFOUND    -5
#define TBERR_INVALIDIMAGE    -6
#define TBERR_INVALIDSCREEN   -7
#define TBERR_INVALIDNAME     -8

/* ======================================================================== */
/* Function Prototypes                                                      */
/* ======================================================================== */

/* TBImage object management */
TBImage *NewTBImage(STRPTR imageName, struct Screen *screen,
                    ULONG precision, struct TagItem *tagList);
VOID DisposeTBImage(TBImage *image);
STRPTR GetTBImageName(TBImage *image);

/* BitMap creation from TBImage */
struct BitMap *NewBitMapFromTBImage(TBImage *image, ULONG size,
                                     ULONG state, BOOL copy);
VOID FreeBitMapFromTBImage(struct BitMap *bitmap);

/* BitmapImage BOOPSI object creation from TBImage */
Object *NewBitmapImageFromTBImage(TBImage *image, ULONG size,
                                    ULONG state, struct TagItem *tagList);

/* Speedbar gadget creation from TBImage */
struct Node *NewSpeedButtonNodeFromTBImage(TBImage *image, ULONG size,
                                            UWORD buttonID, STRPTR helpText,
                                            APTR userData,
                                            struct TagItem *tagList);

/* Complete Speedbar creation from TBImageList */
Object *NewSpeedBarFromTBImageList(TBImageList *list, ULONG size,
                                     STRPTR *imageNames, UWORD *buttonIDs,
                                     STRPTR *helpTexts, WORD left, WORD top,
                                     WORD width, WORD height,
                                     struct TagItem *tagList);

/* Gadtools button creation from TBImage */
struct Gadget *NewGadtoolsButtonFromTBImage(TBImage *image, ULONG size,
                                             struct Gadget *previous,
                                             UWORD gadgetID, WORD left,
                                             WORD top, WORD width, WORD height,
                                             APTR vi, struct TagItem *tagList);

/* Toolbar: horizontal row of Gadtools image buttons (no speedbar.gadget) */
struct Gadget *CreateToolbarFromTBImageList(TBImageList *list,
                                                STRPTR *imageNames,
                                                ULONG count,
                                                struct Gadget **pContext,
                                                APTR vi,
                                                UWORD firstGadgetID,
                                                WORD left,
                                                WORD top,
                                                ULONG size,
                                                LONG spacing,
                                                struct TagItem *tagList);

/* TBImageList object management */
TBImageList *NewTBImageList(struct Screen *screen, ULONG precision,
                             struct TagItem *tagList);
VOID DisposeTBImageList(TBImageList *list);
BOOL AddTBImageToList(TBImageList *list, STRPTR imageName);
TBImage *GetTBImageFromList(TBImageList *list, STRPTR imageName);

/* Batch operations on TBImageList */
ULONG GetAllBitMapsFromTBImageList(TBImageList *list, ULONG size, ULONG state,
                                     struct BitMap **bitmaps, ULONG maxCount);
ULONG GetAllBitmapImagesFromTBImageList(TBImageList *list, ULONG size,
                                          ULONG state, Object **images,
                                          ULONG maxCount);

/* Error handling */
LONG TBErr(VOID);

/* TBIMAGES: assign check (for client checks before building UI) */
LONG TBImagesExists(VOID);

/* Library initialization (optional - called automatically on first use) */
VOID TBInit(VOID);
VOID TBExit(VOID);

#endif /* TB_H */
