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
#include <proto/dos.h>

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
        if (entry && entry->tile_ImageName)
        {
            if (strcmp(entry->tile_ImageName, imageName) == 0)
            {
                /* Already registered */
                Printf("DEBUG: AddTBImageToList: '%s' already in list\n", imageName);
                return TRUE;
            }
        }
        node = node->ln_Succ;
    }
    
    Printf("DEBUG: AddTBImageToList: '%s' not found in list, adding new entry\n", imageName);
    
    /* Create new entry */
    entry = (struct TBImageListEntry *)
        AllocMem(sizeof(struct TBImageListEntry), MEMF_CLEAR);
    if (!entry)
    {
        TBSetError(TBERR_NOMEM);
        return FALSE;
    }
    
        /* Allocate and copy image name */
        entry->tile_ImageName = (STRPTR)AllocMem((ULONG)(strlen(imageName) + 1), MEMF_CLEAR);
    if (!entry->tile_ImageName)
    {
        FreeMem(entry, sizeof(struct TBImageListEntry));
        TBSetError(TBERR_NOMEM);
        return FALSE;
    }
    strcpy(entry->tile_ImageName, imageName);
    
    entry->tile_Image = NULL;  /* Will be loaded lazily */
    
    /* Initialize Node structure - AddTail will set ln_Succ and ln_Pred,
     * but we need to set ln_Type for proper Exec list operation */
    entry->tile_Node.ln_Type = NT_USER;
    entry->tile_Node.ln_Pri = 0;
    entry->tile_Node.ln_Name = NULL;
    /* Don't set ln_Succ and ln_Pred - manual link below handles linking */
    
    Printf("DEBUG: AddTBImageToList: Adding entry=%08lX imageName='%s' - BEFORE link head->ln_Succ=%08lX tail=%08lX\n",
           (unsigned long)entry, imageName, (unsigned long)list->tbil_Images.lh_Head->ln_Succ, (unsigned long)list->tbil_Images.lh_Tail);
    
    /* Link node into list manually (matches exec ADDTAIL macro). Some environments
     * do not link the first node correctly when using AddTail(); this ensures
     * the list is correct. */
    /* NDK SpeedBar.c style: use AddTail(list, node) from exec */
    AddTail(&list->tbil_Images, &entry->tile_Node);
    
    /* Debug: Check list state after AddTail */
    Printf("DEBUG: AddTBImageToList: After AddTail - head->ln_Succ=%08lX, tail=%08lX, entry=%08lX\n",
           (unsigned long)list->tbil_Images.lh_Head->ln_Succ, (unsigned long)list->tbil_Images.lh_Tail, (unsigned long)&entry->tile_Node);
    Printf("DEBUG: AddTBImageToList: Entry node ln_Succ=%08lX, ln_Pred=%08lX\n",
           (unsigned long)entry->tile_Node.ln_Succ, (unsigned long)entry->tile_Node.ln_Pred);
    Printf("DEBUG: AddTBImageToList: Successfully added '%s' to list\n", imageName);
    /* Debug: List all entries after adding */
    {
        struct Node *debugNode;
        ULONG entryCount;
        entryCount = 0;
        debugNode = list->tbil_Images.lh_Head;
        Printf("DEBUG: AddTBImageToList: After adding '%s', first node=%08lX, tail=%08lX\n",
               imageName, (unsigned long)debugNode, (unsigned long)list->tbil_Images.lh_Tail);
        Printf("DEBUG: AddTBImageToList: Is first node == tail? %s\n",
               (debugNode == (struct Node *)&list->tbil_Images.lh_Tail) ? "YES (empty)" : "NO");
        while (debugNode->ln_Succ != NULL)
        {
            struct TBImageListEntry *debugEntry;
            debugEntry = (struct TBImageListEntry *)debugNode;
            entryCount++;
            if (debugEntry && debugEntry->tile_ImageName)
            {
                Printf("DEBUG: AddTBImageToList: After adding '%s', list entry %lu: '%s' (node=%08lX, succ=%08lX)\n",
                       imageName, entryCount, debugEntry->tile_ImageName, (unsigned long)debugNode, (unsigned long)debugNode->ln_Succ);
            }
            else
            {
                Printf("DEBUG: AddTBImageToList: After adding '%s', list entry %lu: (node=%08lX, succ=%08lX) - NULL entry or name\n",
                       imageName, entryCount, (unsigned long)debugNode, (unsigned long)debugNode->ln_Succ);
            }
            debugNode = debugNode->ln_Succ;
        }
        Printf("DEBUG: AddTBImageToList: Total entries in list after adding '%s': %lu\n", imageName, entryCount);
    }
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
    
    /* NDK free_speedbar_list style: iterate from lh_Head */
    Printf("DEBUG: GetTBImageFromList: Looking for '%s' in list\n", imageName);
    Printf("DEBUG: GetTBImageFromList: List head=%08lX, tail=%08lX\n",
           (unsigned long)list->tbil_Images.lh_Head, (unsigned long)list->tbil_Images.lh_Tail);
    node = list->tbil_Images.lh_Head;
    Printf("DEBUG: GetTBImageFromList: Starting iteration, first node=%08lX, tail=%08lX\n",
           (unsigned long)node, (unsigned long)list->tbil_Images.lh_Tail);
    Printf("DEBUG: GetTBImageFromList: Is first node == tail? %s\n",
           (node == (struct Node *)&list->tbil_Images.lh_Tail) ? "YES (empty)" : "NO");
    {
        struct Node *debugNode;
        ULONG entryCount;
        entryCount = 0;
        debugNode = list->tbil_Images.lh_Head;
        while (debugNode->ln_Succ != NULL)
        {
            struct TBImageListEntry *debugEntry;
            debugEntry = (struct TBImageListEntry *)debugNode;
            if (debugEntry && debugEntry->tile_ImageName)
            {
                entryCount++;
                Printf("DEBUG: GetTBImageFromList: List entry %lu: '%s'\n", 
                       entryCount, debugEntry->tile_ImageName);
            }
            debugNode = debugNode->ln_Succ;
        }
        Printf("DEBUG: GetTBImageFromList: Total entries in list: %lu\n", entryCount);
    }
    while (node->ln_Succ != NULL)
    {
        entry = (struct TBImageListEntry *)node;
        
        if (entry)
        {
            if (entry->tile_ImageName)
            {
                Printf("DEBUG: GetTBImageFromList: Checking entry: '%s' vs '%s'\n", 
                       entry->tile_ImageName, imageName);
                if (strcmp(entry->tile_ImageName, imageName) == 0)
            {
                /* Found - check if already loaded */
                Printf("DEBUG: GetTBImageFromList: MATCH entry=%08lX entry->tile_ImageName='%s' entry->tile_Image=%08lX\n",
                       (unsigned long)entry, entry->tile_ImageName, (unsigned long)entry->tile_Image);
                if (entry->tile_Image)
                {
                    Printf("DEBUG: GetTBImageFromList: returning cached tile_Image %08lX for '%s'\n",
                           (unsigned long)entry->tile_Image, imageName);
                    return entry->tile_Image;
                }
                
                /* Not loaded yet - load it now */
                Printf("DEBUG: GetTBImageFromList: Lazy loading image '%s' (not yet in cache)\n", imageName);
                tags[0].ti_Tag = TBA_SizeMask;
                tags[0].ti_Data = list->tbil_SizeMask;
                tags[1].ti_Tag = TAG_DONE;
                
                entry->tile_Image = NewTBImage(imageName, list->tbil_Screen,
                                               list->tbil_Precision, tags);
                if (!entry->tile_Image)
                {
                    Printf("ERROR: GetTBImageFromList: NewTBImage failed for '%s' (error: %ld)\n", 
                           imageName, TBErr());
                }
                else
                {
                    Printf("DEBUG: GetTBImageFromList: Successfully loaded image '%s' -> tile_Image=%08lX returning\n",
                           imageName, (unsigned long)entry->tile_Image);
                }
                return entry->tile_Image;
            }
            }
            else
            {
                Printf("DEBUG: GetTBImageFromList: Entry found but tile_ImageName is NULL\n");
            }
        }
        else
        {
            Printf("DEBUG: GetTBImageFromList: Entry is NULL\n");
        }
        
        node = node->ln_Succ;
    }
    
    /* Not found in list */
    Printf("ERROR: GetTBImageFromList: '%s' not found in list after checking all entries\n", imageName);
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
