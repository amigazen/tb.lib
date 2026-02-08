/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_gadtools.c - Gadtools button creation from TBImage
*/

#include "tb_private.h"
#include <proto/intuition.h>
#include <proto/gadtools.h>
#include <proto/exec.h>
#include <libraries/gadtools.h>

/*
** NewGadtoolsButtonFromTBImage - Create a Gadtools button gadget
*/
struct Gadget *NewGadtoolsButtonFromTBImage(TBImage *image, ULONG size,
                                             struct Gadget *previous,
                                             UWORD gadgetID, WORD left,
                                             WORD top, WORD width, WORD height,
                                             APTR vi, struct TagItem *tagList)
{
    struct Gadget *gadget;
    struct NewGadget newGad;
    struct TagItem tags[10];
    ULONG tagCount;
    Object *normalImage;
    Object *selectedImage;
    
    TBSetError(TBERR_NOERROR);
    
    if (!image)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    /* Get normal and selected state images */
    /* These are cached objects owned by the TBImage - do NOT dispose them */
    normalImage = NewBitmapImageFromTBImage(image, size, TB_STATE_NORMAL, NULL);
    if (!normalImage)
    {
        return NULL;
    }
    
    selectedImage = NewBitmapImageFromTBImage(image, size, TB_STATE_SELECTED, NULL);
    if (!selectedImage)
    {
        /* Do NOT dispose normalImage - it's cached and owned by TBImage */
        return NULL;
    }
    
    /* Build tag list for CreateGadgetA */
    /* BUTTON_KIND only supports GA_Disabled and GA_Immediate tags */
    /* Position/size are set in NewGadget structure, not tags */
    tagCount = 0;
    
    /* Add user-provided tags */
    if (tagList)
    {
        while (tagList->ti_Tag != TAG_DONE && tagCount < 9)
        {
            tags[tagCount] = *tagList;
            tagCount++;
            tagList++;
        }
    }
    
    tags[tagCount].ti_Tag = TAG_DONE;
    
    /* Create NewGadget structure */
    /* Position, size, and ID are set in NewGadget, not tags */
    newGad.ng_LeftEdge = left;
    newGad.ng_TopEdge = top;
    newGad.ng_Width = width;
    newGad.ng_Height = height;
    newGad.ng_GadgetText = NULL;
    newGad.ng_TextAttr = NULL;
    newGad.ng_GadgetID = gadgetID;
    newGad.ng_VisualInfo = vi;
    newGad.ng_Flags = 0;
    newGad.ng_UserData = NULL;
    
    if (!GadToolsBase)
    {
        TBSetError(TBERR_INVALIDIMAGE);
        /* Do NOT dispose images - they're cached and owned by TBImage */
        return NULL;
    }
    
    /* Note: CreateGadgetA requires a previous gadget (cannot be NULL) */
    /* For the first gadget, client should use CreateContext() first */
    if (!previous)
    {
        TBSetError(TBERR_INVALIDNAME);
        /* Do NOT dispose images - they're cached and owned by TBImage */
        return NULL;
    }
    
    /* Create button gadget using GENERIC_KIND since BUTTON_KIND doesn't support images */
    /* We'll set the images manually after creation */
    gadget = CreateGadgetA(GENERIC_KIND, previous, &newGad, tags);
    if (!gadget)
    {
        TBSetError(TBERR_NOMEM);
        /* Do NOT dispose images - they're cached and owned by TBImage */
        return NULL;
    }
    
    /* Set up as a boolean gadget with images */
    /* This is the standard way to create image buttons with gadtools */
    gadget->GadgetType |= GTYP_BOOLGADGET;
    gadget->Activation |= GACT_RELVERIFY;
    gadget->GadgetRender = (struct Image *)normalImage;
    gadget->SelectRender = (struct Image *)selectedImage;
    gadget->Flags |= GFLG_GADGIMAGE | GFLG_GADGHIMAGE;
    
    return gadget;
}
