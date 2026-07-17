/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_list.c - TBImageList object management
*/

#include "tb_private.h"
#include <string.h>
#include <exec/lists.h>
#include <proto/intuition.h>
#include <proto/exec.h>
#include <proto/utility.h>
#include <proto/alib.h>

/*
** NewTBImageList - Create a new TBImageList object
*/
TBImageList *NewTBImageList(struct Screen *screen, ULONG precision,
                             struct TagItem *tagList)
{
    TBImageList *list;
    struct TagItem *foundTag;
    STRPTR *imageNames;
    ULONG sizeMask;
    struct Screen *actualScreen;
    ULONG i;
    
    /* Initialize error */
    TBSetError(TBERR_NOERROR);
    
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
    
    /* Allocate list structure */
    list = (TBImageList *)AllocMem(sizeof(TBImageList), MEMF_CLEAR);
    if (!list)
    {
        TBSetError(TBERR_NOMEM);
        return NULL;
    }
    
    /* Initialize list */
    NewList(&list->tbil_Images);
    list->tbil_Screen = actualScreen;
    list->tbil_Precision = precision;
    list->tbil_SizeMask = sizeMask;
    
    /* Process TBA_ImageNames if provided */
    if (tagList)
    {
        foundTag = FindTagItem(TBA_ImageNames, tagList);
        if (foundTag)
        {
            imageNames = (STRPTR *)foundTag->ti_Data;
            if (imageNames)
            {
                i = 0;
                while (imageNames[i])
                {
                    AddTBImageToList(list, imageNames[i]);
                    i++;
                }
            }
        }
    }
    
    return list;
}

/*
** DisposeTBImageList - Dispose a TBImageList object
*/
VOID DisposeTBImageList(TBImageList *list)
{
    struct TBImageListEntry *entry;
    struct Node *node, *next;
    
    if (!list)
        return;
    
    /* NDK free_speedbar_list style: iterate from lh_Head */
    node = list->tbil_Images.lh_Head;
    while (node->ln_Succ != NULL)
    {
        next = node->ln_Succ;
        entry = (struct TBImageListEntry *)node;
        
        if (entry->tile_Image)
        {
            DisposeTBImage(entry->tile_Image);
        }
        
        if (entry->tile_ImageName)
        {
            FreeMem(entry->tile_ImageName, (ULONG)(strlen(entry->tile_ImageName) + 1));
        }
        
        FreeMem(entry, sizeof(struct TBImageListEntry));
        node = next;
    }
    
    /* No need to unlock screen - we never locked it */
    
    /* Free the structure */
    FreeMem(list, sizeof(TBImageList));
}

/*
** AddTBImageToList - Register an image name with the list
*/
BOOL AddTBImageToList(TBImageList *list, STRPTR imageName)
{
    struct TBImageListEntry *entry;
    struct Node *node;
    
    if (!list || !imageName)
    {
        TBSetError(TBERR_INVALIDNAME);
        return FALSE;
    }
    
    node = list->tbil_Images.lh_Head;
    while (node->ln_Succ != NULL)
    {
        entry = (struct TBImageListEntry *)node;
        if (entry->tile_ImageName &&
            strcmp(entry->tile_ImageName, imageName) == 0)
        {
            return TRUE;  /* already registered */
        }
        node = node->ln_Succ;
    }
    
    entry = (struct TBImageListEntry *)
        AllocMem(sizeof(struct TBImageListEntry), MEMF_CLEAR);
    if (!entry)
    {
        TBSetError(TBERR_NOMEM);
        return FALSE;
    }
    
    entry->tile_ImageName = (STRPTR)AllocMem((ULONG)(strlen(imageName) + 1), MEMF_CLEAR);
    if (!entry->tile_ImageName)
    {
        FreeMem(entry, sizeof(struct TBImageListEntry));
        TBSetError(TBERR_NOMEM);
        return FALSE;
    }
    strcpy(entry->tile_ImageName, imageName);
    entry->tile_Image = NULL;  /* loaded lazily by GetTBImageFromList */
    entry->tile_Node.ln_Type = NT_USER;
    entry->tile_Node.ln_Pri = 0;
    entry->tile_Node.ln_Name = entry->tile_ImageName;
    
    AddTail(&list->tbil_Images, &entry->tile_Node);
    return TRUE;
}

/*
** GetTBImageFromList - Get a TBImage from the list (lazy loading)
*/
TBImage *GetTBImageFromList(TBImageList *list, STRPTR imageName)
{
    struct TBImageListEntry *entry;
    struct Node *node;
    struct TagItem tags[2];
    
    if (!list || !imageName)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    node = list->tbil_Images.lh_Head;
    while (node->ln_Succ != NULL)
    {
        entry = (struct TBImageListEntry *)node;
        if (entry->tile_ImageName &&
            strcmp(entry->tile_ImageName, imageName) == 0)
        {
            if (entry->tile_Image)
                return entry->tile_Image;
            
            tags[0].ti_Tag = TBA_SizeMask;
            tags[0].ti_Data = list->tbil_SizeMask;
            tags[1].ti_Tag = TAG_DONE;
            
            entry->tile_Image = NewTBImage(imageName, list->tbil_Screen,
                                           list->tbil_Precision, tags);
            return entry->tile_Image;
        }
        node = node->ln_Succ;
    }
    
    TBSetError(TBERR_INVALIDNAME);
    return NULL;
}

/*
** GetAllBitMapsFromTBImageList - Get all BitMaps for a state and size
*/
ULONG GetAllBitMapsFromTBImageList(TBImageList *list, ULONG size, ULONG state,
                                     struct BitMap **bitmaps, ULONG maxCount)
{
    struct TBImageListEntry *entry;
    struct Node *node;
    ULONG count;
    struct BitMap *bitmap;
    
    if (!list || !bitmaps || maxCount == 0)
    {
        return 0;
    }
    
    count = 0;
    node = list->tbil_Images.lh_Head;
    while (node->ln_Succ != NULL && count < maxCount)
    {
        entry = (struct TBImageListEntry *)node;
        
        if (entry)
        {
            /* Ensure image is loaded */
            if (!entry->tile_Image)
            {
                entry->tile_Image = GetTBImageFromList(list, entry->tile_ImageName);
            }
            
            if (entry->tile_Image)
            {
                bitmap = NewBitMapFromTBImage(entry->tile_Image, size, state, FALSE);
                if (bitmap)
                {
                    bitmaps[count] = bitmap;
                    count++;
                }
            }
        }
        
        node = node->ln_Succ;
    }
    
    return count;
}

/*
** GetAllBitmapImagesFromTBImageList - Get all BitmapImage objects
*/
ULONG GetAllBitmapImagesFromTBImageList(TBImageList *list, ULONG size,
                                          ULONG state, Object **images,
                                          ULONG maxCount)
{
    struct TBImageListEntry *entry;
    struct Node *node;
    ULONG count;
    Object *obj;
    
    if (!list || !images || maxCount == 0)
    {
        return 0;
    }
    
    count = 0;
    node = list->tbil_Images.lh_Head;
    while (node->ln_Succ != NULL && count < maxCount)
    {
        entry = (struct TBImageListEntry *)node;
        
        if (entry)
        {
            /* Ensure image is loaded */
            if (!entry->tile_Image)
            {
                entry->tile_Image = GetTBImageFromList(list, entry->tile_ImageName);
            }
            
            if (entry->tile_Image)
            {
                obj = NewBitmapImageFromTBImage(entry->tile_Image, size, state, NULL);
                if (obj)
                {
                    images[count] = obj;
                    count++;
                }
            }
        }
        
        node = node->ln_Succ;
    }
    
    return count;
}
