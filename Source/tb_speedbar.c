/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_speedbar.c - Speedbar gadget creation from TBImage
**
** Notes from speedbar.gadget usage (ReAction/forums, gadgets/speedbar.h):
** - SBNA_MXGroup: header says (BOOL) but use as group number (0,1,2...); same number =
**   mutually exclusive. SBNA_Toggle implied. SPEEDBAR_SelectedNode is OM_NOTIFY only.
** - To change node attrs (e.g. SBNA_Selected): detach list (SPEEDBAR_Buttons ~0), modify
**   with SetSpeedButtonNodeAttrsA, reattach (SPEEDBAR_Buttons &list).
** - Find node by button ID: walk list, match node->ln_Pri to GADGETUP Code (no built-in).
** - SBNA_Spacing: OS3.2 places space to right of button; other versions to left.
*/

#include "tb_private.h"
#include <proto/intuition.h>
#include <proto/exec.h>
#include <proto/alib.h>
#include <gadgets/speedbar.h>
#include <proto/speedbar.h>

/*
** NewSpeedButtonNodeFromTBImage - Create a SpeedButton node
*/
struct Node *NewSpeedButtonNodeFromTBImage(TBImage *image, ULONG size,
                                            UWORD buttonID, STRPTR helpText,
                                            APTR userData,
                                            struct TagItem *tagList)
{
    struct Node *node;
    struct TagItem tags[12];  /* Increased size to accommodate all possible tags */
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
    
    /* Build tag list for AllocSpeedButtonNodeA */
    tagCount = 0;
    
    tags[tagCount].ti_Tag = SBNA_Image;
    tags[tagCount].ti_Data = (ULONG)normalImage;
    tagCount++;
    
    tags[tagCount].ti_Tag = SBNA_SelImage;
    tags[tagCount].ti_Data = (ULONG)selectedImage;
    tagCount++;
    
    /* Set default attributes like the example */
    tags[tagCount].ti_Tag = SBNA_Enabled;
    tags[tagCount].ti_Data = TRUE;
    tagCount++;
    
    /* Minimal spacing so 24px AISS icons fit within speedbar height */
    tags[tagCount].ti_Tag = SBNA_Spacing;
    tags[tagCount].ti_Data = 0;
    tagCount++;
    
    tags[tagCount].ti_Tag = SBNA_Highlight;
    tags[tagCount].ti_Data = SBH_RECESS;
    tagCount++;
    
    if (helpText)
    {
        tags[tagCount].ti_Tag = SBNA_Help;
        tags[tagCount].ti_Data = (ULONG)helpText;
        tagCount++;
    }
    
    if (userData)
    {
        tags[tagCount].ti_Tag = SBNA_UserData;
        tags[tagCount].ti_Data = (ULONG)userData;
        tagCount++;
    }
    
    /* Add user-provided tags */
    if (tagList)
    {
        while (tagList->ti_Tag != TAG_DONE && tagCount < 11)
        {
            tags[tagCount] = *tagList;
            tagCount++;
            tagList++;
        }
    }
    
    tags[tagCount].ti_Tag = TAG_DONE;
    
    /* Allocate speed button node (speedbar_gc: nodes must be from AllocSpeedButtonNodeA only).
     * First arg is button ID, stored in node->ln_Pri (BYTE per autodoc; 0-255). */
    if (!SpeedBarBase)
    {
        TBInit();
        if (!SpeedBarBase)
        {
            TBSetError(TBERR_INVALIDIMAGE);
            return NULL;
        }
    }
    
    node = AllocSpeedButtonNodeA((ULONG)buttonID, tags);
    if (!node)
    {
        TBSetError(TBERR_NOMEM);
        return NULL;
    }
    
    return node;
}

/*
** NewSpeedBarFromTBImageList - Create complete Speedbar from list
*/
Object *NewSpeedBarFromTBImageList(TBImageList *list, ULONG size,
                                     STRPTR *imageNames, UWORD *buttonIDs,
                                     STRPTR *helpTexts, WORD left, WORD top,
                                     WORD width, WORD height,
                                     struct TagItem *tagList)
{
    struct List buttonList;
    struct Node *node;
    struct Node *next;
    ULONG i;
    TBImage *image;
    UWORD buttonID;
    STRPTR helpText;
    struct TagItem sbTags[10];
    ULONG sbTagCount;
    Class *speedbarClass;
    Object *speedbarObj;
    
    TBSetError(TBERR_NOERROR);
    
    if (!list || !imageNames)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    NewList(&buttonList);
    
    /* Create button nodes for each image */
    /* Safety: Stop on NULL pointer to prevent reading beyond array */
    /* Also limit iterations to prevent infinite loops from corrupted arrays */
    i = 0;
    while (imageNames[i] && i < 1000)
    {
        image = GetTBImageFromList(list, imageNames[i]);
        if (!image)
        {
            i++;
            continue;
        }
        
        buttonID = buttonIDs ? buttonIDs[i] : (i + 1);
        helpText = helpTexts ? helpTexts[i] : NULL;
        
        node = NewSpeedButtonNodeFromTBImage(image, size, buttonID,
                                             helpText, NULL, NULL);
        if (node)
            AddTail(&buttonList, node);
        
        i++;
    }
    
    /* Check if we created any buttons */
    if (buttonList.lh_Head == (struct Node *)&buttonList.lh_Tail)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    /* Create Speedbar gadget object */
    if (!SpeedBarBase)
    {
        TBInit();
        if (!SpeedBarBase)
        {
            node = buttonList.lh_Head;
            while (node->ln_Succ != NULL)
            {
                next = node->ln_Succ;
                FreeSpeedButtonNode(node);
                node = next;
            }
            TBSetError(TBERR_INVALIDIMAGE);
            return NULL;
        }
    }
    
    /* Build tag list for speedbar object */
    sbTagCount = 0;
    
    sbTags[sbTagCount].ti_Tag = SPEEDBAR_Buttons;
    sbTags[sbTagCount].ti_Data = (ULONG)&buttonList;
    sbTagCount++;
    
    sbTags[sbTagCount].ti_Tag = GA_Left;
    sbTags[sbTagCount].ti_Data = left;
    sbTagCount++;
    
    sbTags[sbTagCount].ti_Tag = GA_Top;
    sbTags[sbTagCount].ti_Data = top;
    sbTagCount++;
    
    sbTags[sbTagCount].ti_Tag = GA_Width;
    sbTags[sbTagCount].ti_Data = width;
    sbTagCount++;
    
    sbTags[sbTagCount].ti_Tag = GA_Height;
    sbTags[sbTagCount].ti_Data = height;
    sbTagCount++;
    
    /* Add user-provided tags */
    if (tagList)
    {
        while (tagList->ti_Tag != TAG_DONE && sbTagCount < 9)
        {
            sbTags[sbTagCount] = *tagList;
            sbTagCount++;
            tagList++;
        }
    }
    
    sbTags[sbTagCount].ti_Tag = TAG_DONE;
    
    speedbarClass = SPEEDBAR_GetClass();
    if (!speedbarClass)
    {
        node = buttonList.lh_Head;
        while (node->ln_Succ != NULL)
        {
            next = node->ln_Succ;
            FreeSpeedButtonNode(node);
            node = next;
        }
        TBSetError(TBERR_INVALIDIMAGE);
        return NULL;
    }
    
    speedbarObj = NewObjectA((struct IClass *)speedbarClass, NULL, sbTags);
    if (!speedbarObj)
    {
        node = buttonList.lh_Head;
        while (node->ln_Succ != NULL)
        {
            next = node->ln_Succ;
            FreeSpeedButtonNode(node);
            node = next;
        }
        TBSetError(TBERR_NOMEM);
        return NULL;
    }
    
    return speedbarObj;
}
