/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_bitmapimage.c - BitmapImage BOOPSI object creation from TBImage
*/

#include "tb_private.h"
#include <proto/intuition.h>
#include <proto/datatypes.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <intuition/imageclass.h>
#include <images/bitmap.h>
#include <proto/bitmap.h>

/*
** NewBitmapImageFromTBImage - Create a BitmapImage BOOPSI object
*/
Object *NewBitmapImageFromTBImage(TBImage *image, ULONG size,
                                    ULONG state, struct TagItem *tagList)
{
    ULONG sizeIndex;
    ULONG stateIndex;
    Object *bitmapImage;
    struct TagItem tags[10];
    ULONG tagCount;
    STRPTR imagePath;
    Class *bitmapClass;
    
    TBSetError(TBERR_NOERROR);
    
    if (!image)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    sizeIndex = TBGetSizeIndex(size);
    stateIndex = TBGetStateIndex(state);
    
    if (sizeIndex >= 4 || stateIndex >= 4)
    {
        TBSetError(TBERR_INVALIDNAME);
        return NULL;
    }
    
    /* Check if already created */
    if (image->tbi_BitmapImages[sizeIndex][stateIndex])
    {
        return image->tbi_BitmapImages[sizeIndex][stateIndex];
    }
    
    /* Get image file path */
    imagePath = TBGetImagePath(image->tbi_ImageName, size, state);
    if (!imagePath)
    {
        TBSetError(TBERR_FILENOTFOUND);
        return NULL;
    }
    
    /* Log the image path being loaded */
    Printf("DEBUG: NewBitmapImageFromTBImage: Loading image from path: %s\n", imagePath);
    Printf("DEBUG:   imageName='%s', size=%lu, state=%lu\n", 
           image->tbi_ImageName ? image->tbi_ImageName : "(null)", size, state);
    
    /* Build tag list for bitmapimage class */
    /* Single path: Always use BITMAP_SourceFile - bitmapimage handles datatypes loading */
    /* For direct BitMap access, clients can extract it via GetAttr(BITMAP_BitMap) */
    tagCount = 0;
    
    tags[tagCount].ti_Tag = BITMAP_SourceFile;
    tags[tagCount].ti_Data = (ULONG)imagePath;
    tagCount++;
    
    tags[tagCount].ti_Tag = BITMAP_Screen;
    tags[tagCount].ti_Data = (ULONG)image->tbi_Screen;
    tagCount++;
    
    tags[tagCount].ti_Tag = BITMAP_Precision;
    tags[tagCount].ti_Data = image->tbi_Precision;
    tagCount++;
    
    /* Use transparent mask so images with transparent color (e.g. fuchsia) render correctly */
    tags[tagCount].ti_Tag = BITMAP_Masking;
    tags[tagCount].ti_Data = TRUE;
    tagCount++;
    
    tags[tagCount].ti_Tag = IA_Left;
    tags[tagCount].ti_Data = 0;
    tagCount++;
    
    tags[tagCount].ti_Tag = IA_Top;
    tags[tagCount].ti_Data = 0;
    tagCount++;
    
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
    
    /* Create bitmapimage BOOPSI object */
    /* bitmapimage handles datatypes loading internally via BITMAP_SourceFile */
    /* Check that BitMapBase is open before calling BITMAP_GetClass() */
    if (!BitMapBase)
    {
        FreeMem(imagePath, (ULONG)(strlen(imagePath) + 1));
        TBSetError(TBERR_INVALIDIMAGE);
        return NULL;
    }
    
    bitmapClass = BITMAP_GetClass();
    if (!bitmapClass)
    {
        FreeMem(imagePath, (ULONG)(strlen(imagePath) + 1));
        TBSetError(TBERR_INVALIDIMAGE);
        return NULL;
    }
    
    bitmapImage = NewObjectA((struct IClass *)bitmapClass, NULL, tags);
    
    /* Free the path string - bitmapimage class should have copied it internally */
    FreeMem(imagePath, (ULONG)(strlen(imagePath) + 1));
    imagePath = NULL;  /* Prevent accidental reuse */
    
    if (!bitmapImage)
    {
        LONG ioErr;
        ioErr = IoErr();
        Printf("ERROR: NewBitmapImageFromTBImage: NewObjectA failed for image '%s' (size=%lu, state=%lu)\n",
               image->tbi_ImageName ? image->tbi_ImageName : "(null)", size, state);
        Printf("ERROR:   IoErr() = %ld\n", ioErr);
        TBSetError(TBERR_INVALIDIMAGE);
        /* Don't cache NULL pointer - leave it as NULL so it can be retried */
        return NULL;
    }
    
    Printf("DEBUG: NewBitmapImageFromTBImage: Successfully created bitmapimage object for '%s'\n",
           image->tbi_ImageName ? image->tbi_ImageName : "(null)");
    
    /* Cache the object only if creation succeeded */
    image->tbi_BitmapImages[sizeIndex][stateIndex] = bitmapImage;
    
    return bitmapImage;
}
