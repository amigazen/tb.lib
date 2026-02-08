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
#include <proto/dos.h>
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
    
    Printf("DEBUG: NewSpeedButtonNodeFromTBImage: Building tag list (buttonID=%u)\n", buttonID);
    Printf("DEBUG:   normalImage=%08lX, selectedImage=%08lX\n", (unsigned long)normalImage, (unsigned long)selectedImage);
    
    tags[tagCount].ti_Tag = SBNA_Image;
    tags[tagCount].ti_Data = (ULONG)normalImage;
    Printf("DEBUG:   tag[%lu]: SBNA_Image = %08lX\n", tagCount, (unsigned long)normalImage);
    tagCount++;
    
    tags[tagCount].ti_Tag = SBNA_SelImage;
    tags[tagCount].ti_Data = (ULONG)selectedImage;
    Printf("DEBUG:   tag[%lu]: SBNA_SelImage = %08lX\n", tagCount, (unsigned long)selectedImage);
    tagCount++;
    
    /* Set default attributes like the example */
    tags[tagCount].ti_Tag = SBNA_Enabled;
    tags[tagCount].ti_Data = TRUE;
    Printf("DEBUG:   tag[%lu]: SBNA_Enabled = TRUE\n", tagCount);
    tagCount++;
    
    /* Minimal spacing so 24px AISS icons fit within speedbar height */
    tags[tagCount].ti_Tag = SBNA_Spacing;
    tags[tagCount].ti_Data = 0;
    tagCount++;
    
    tags[tagCount].ti_Tag = SBNA_Highlight;
    tags[tagCount].ti_Data = SBH_RECESS;
    Printf("DEBUG:   tag[%lu]: SBNA_Highlight = SBH_RECESS\n", tagCount);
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
        Printf("WARNING: NewSpeedButtonNodeFromTBImage: SpeedBarBase is NULL, calling TBInit()\n");
        TBInit();
        if (!SpeedBarBase)
        {
            Printf("ERROR: NewSpeedButtonNodeFromTBImage: SpeedBarBase is still NULL after TBInit (error: %ld)\n", IoErr());
            TBSetError(TBERR_INVALIDIMAGE);
            /* Do NOT dispose images - they're cached and owned by TBImage */
            return NULL;
        }
    }
    
    /* Debug: Verify tagCount before printing */
    Printf("DEBUG: NewSpeedButtonNodeFromTBImage: tagCount value is %lu (should be 5)\n", (unsigned long)tagCount);
    Printf("DEBUG: NewSpeedButtonNodeFromTBImage: Calling AllocSpeedButtonNodeA(buttonID=%u, tagCount=%lu)\n",
           (unsigned int)buttonID, (unsigned long)tagCount);
    Printf("DEBUG:   normalImage=%08lX, selectedImage=%08lX\n", (unsigned long)normalImage, (unsigned long)selectedImage);
    node = AllocSpeedButtonNodeA((ULONG)buttonID, tags);
    if (!node)
    {
        LONG ioErr;
        ioErr = IoErr();
        Printf("ERROR: NewSpeedButtonNodeFromTBImage: AllocSpeedButtonNodeA failed (IoErr=%ld)\n", ioErr);
        Printf("ERROR:   buttonID=%u, normalImage=%08lX, selectedImage=%08lX\n",
               buttonID, (unsigned long)normalImage, (unsigned long)selectedImage);
        TBSetError(TBERR_NOMEM);
        /* Do NOT dispose images - they're cached and owned by TBImage */
        return NULL;
    }
    
    Printf("DEBUG: NewSpeedButtonNodeFromTBImage: Successfully created button node (buttonID=%u)\n", buttonID);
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
        Printf("DEBUG: NewSpeedBarFromTBImageList: Processing image %lu: '%s'\n", i, imageNames[i] ? imageNames[i] : "(null)");
        image = GetTBImageFromList(list, imageNames[i]);
        if (!image)
        {
            Printf("ERROR: NewSpeedBarFromTBImageList: GetTBImageFromList failed for '%s' (error: %ld)\n",
                   imageNames[i] ? imageNames[i] : "(null)", TBErr());
            /* Skip this image, continue with next */
            i++;
            continue;
        }
        
        buttonID = buttonIDs ? buttonIDs[i] : (i + 1);
        helpText = helpTexts ? helpTexts[i] : NULL;
        
        Printf("DEBUG: NewSpeedBarFromTBImageList: Creating button node for '%s' (i=%lu, buttonIDs=%08lX, buttonID=%u)\n",
               imageNames[i] ? imageNames[i] : "(null)", i, (unsigned long)buttonIDs, buttonID);
        if (buttonIDs)
        {
            Printf("DEBUG:   buttonIDs[%lu] = %u\n", i, buttonIDs[i]);
        }
        node = NewSpeedButtonNodeFromTBImage(image, size, buttonID,
                                             helpText, NULL, NULL);
        if (!node)
        {
            Printf("ERROR: NewSpeedBarFromTBImageList: NewSpeedButtonNodeFromTBImage failed for '%s' (error: %ld)\n",
                   imageNames[i] ? imageNames[i] : "(null)", TBErr());
        }
        else
        {
            Printf("DEBUG: NewSpeedBarFromTBImageList: Successfully created button node for '%s'\n",
                   imageNames[i] ? imageNames[i] : "(null)");
            AddTail(&buttonList, node);
        }
        
        i++;
    }
    
    /* Warn if we hit the iteration limit */
    if (i >= 1000)
    {
        Printf("WARNING: NewSpeedBarFromTBImageList: Stopped after 1000 iterations (possible corrupted array)\n");
    }
    
    /* Check if we created any buttons */
    if (buttonList.lh_Head == (struct Node *)&buttonList.lh_Tail)
    {
        /* No buttons were created - free any resources and return error */
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    /* Create Speedbar gadget object */
    /* Auto-initialize library if needed */
    if (!SpeedBarBase)
    {
        Printf("WARNING: NewSpeedBarFromTBImageList: SpeedBarBase is NULL, calling TBInit()\n");
        TBInit();
        if (!SpeedBarBase)
        {
            Printf("ERROR: NewSpeedBarFromTBImageList: SpeedBarBase is still NULL after TBInit (error: %ld)\n", IoErr());
            /* Free button list */
            /* Start from first real entry (skip sentinel head node) */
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
    
    /* Create speedbar object */
    Printf("DEBUG: NewSpeedBarFromTBImageList: Getting speedbar class...\n");
    speedbarClass = SPEEDBAR_GetClass();
    if (!speedbarClass)
    {
        Printf("ERROR: NewSpeedBarFromTBImageList: SPEEDBAR_GetClass() returned NULL\n");
        /* Free button list (NDK free_speedbar_list style: from lh_Head) */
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
    
    Printf("DEBUG: NewSpeedBarFromTBImageList: Creating speedbar object (left=%d, top=%d, width=%d, height=%d)\n",
           left, top, width, height);
    /* Count buttons in list for debugging */
    {
        struct Node *countNode;
        ULONG buttonCount;
        buttonCount = 0;
        countNode = buttonList.lh_Head;
        while (countNode->ln_Succ != NULL)
        {
            buttonCount++;
            countNode = countNode->ln_Succ;
        }
        Printf("DEBUG: NewSpeedBarFromTBImageList: Button list has %lu buttons\n", buttonCount);
    }
    speedbarObj = NewObjectA((struct IClass *)speedbarClass, NULL, sbTags);
    if (!speedbarObj)
    {
        LONG ioErr;
        ioErr = IoErr();
        Printf("ERROR: NewSpeedBarFromTBImageList: NewObjectA failed (IoErr=%ld)\n", ioErr);
        /* Free button list (NDK free_speedbar_list style) */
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
    
    Printf("DEBUG: NewSpeedBarFromTBImageList: Successfully created speedbar object\n");
    return speedbarObj;
}
