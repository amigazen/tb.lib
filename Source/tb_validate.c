/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_validate.c - TBIMAGES: assign and directory validation
**
** Lock of TBIMAGES: is done with process pr_WindowPtr set to -1 so that
** no "insert volume" requester is shown; Lock fails if assign is unavailable.
*/

#include "tb_private.h"
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <proto/dos.h>
#include <proto/exec.h>

/* Cache successful TBIMAGES: check so NewTBImage is not Lock+Examine per image */
static BOOL TBImagesChecked = FALSE;
static LONG TBImagesCheckResult = TBERR_ASSIGNNOTFOUND;

/*
** TBImagesExists - Check if TBIMAGES: assign exists and is valid
** Uses pr_WindowPtr = (struct Window *)-1 during Lock to suppress requesters.
** Successful results are cached for the process lifetime.
*/
LONG TBImagesExists(VOID)
{
    BPTR lock;
    struct FileInfoBlock *fib;
    struct Process *proc;
    struct Window *saved_window;

    if (TBImagesChecked && TBImagesCheckResult == TBERR_NOERROR)
        return TBERR_NOERROR;

    if (!DOSBase)
    {
        DOSBase = (struct DosLibrary *)OpenLibrary("dos.library", 0);
        if (!DOSBase)
        {
            TBSetError(TBERR_ASSIGNNOTFOUND);
            return TBERR_ASSIGNNOTFOUND;
        }
    }

    proc = (struct Process *)FindTask(NULL);
    saved_window = proc->pr_WindowPtr;
    proc->pr_WindowPtr = (struct Window *)-1;
    lock = Lock("TBIMAGES:", ACCESS_READ);
    proc->pr_WindowPtr = saved_window;
    if (!lock)
    {
        TBSetError(TBERR_ASSIGNNOTFOUND);
        return TBERR_ASSIGNNOTFOUND;
    }
    
    fib = (struct FileInfoBlock *)
        AllocMem(sizeof(struct FileInfoBlock), MEMF_CLEAR);
    if (!fib)
    {
        UnLock(lock);
        TBSetError(TBERR_NOMEM);
        return TBERR_NOMEM;
    }
    
    if (Examine(lock, fib))
    {
        if (fib->fib_DirEntryType < 0)
        {
            /* Not a directory */
            TBSetError(TBERR_DIRECTORYINVALID);
            FreeMem(fib, sizeof(struct FileInfoBlock));
            UnLock(lock);
            return TBERR_DIRECTORYINVALID;
        }
    }
    else
    {
        TBSetError(TBERR_DIRECTORYINVALID);
        FreeMem(fib, sizeof(struct FileInfoBlock));
        UnLock(lock);
        return TBERR_DIRECTORYINVALID;
    }
    
    FreeMem(fib, sizeof(struct FileInfoBlock));
    UnLock(lock);

    TBImagesChecked = TRUE;
    TBImagesCheckResult = TBERR_NOERROR;
    return TBERR_NOERROR;
}

/*
** TBValidateDirectory - Check if TBIMAGES: directory is populated
** Uses pr_WindowPtr = (struct Window *)-1 during Lock to suppress requesters.
*/
LONG TBValidateDirectory(VOID)
{
    BPTR lock;
    struct FileInfoBlock *fib;
    LONG found;
    struct Process *proc;
    struct Window *saved_window;

    found = 0;
    if (!DOSBase)
    {
        DOSBase = (struct DosLibrary *)OpenLibrary("dos.library", 0);
        if (!DOSBase)
        {
            TBSetError(TBERR_ASSIGNNOTFOUND);
            return TBERR_ASSIGNNOTFOUND;
        }
    }

    proc = (struct Process *)FindTask(NULL);
    saved_window = proc->pr_WindowPtr;
    proc->pr_WindowPtr = (struct Window *)-1;
    lock = Lock("TBIMAGES:", ACCESS_READ);
    proc->pr_WindowPtr = saved_window;
    if (!lock)
    {
        TBSetError(TBERR_ASSIGNNOTFOUND);
        return TBERR_ASSIGNNOTFOUND;
    }
    
    fib = (struct FileInfoBlock *)
        AllocMem(sizeof(struct FileInfoBlock), MEMF_CLEAR);
    if (!fib)
    {
        UnLock(lock);
        TBSetError(TBERR_NOMEM);
        return TBERR_NOMEM;
    }
    
    /* Try to find at least one file in the directory */
    if (Examine(lock, fib))
    {
        /* Look for files (not directories) */
        /* fib_DirEntryType is positive for directories, negative for files */
        while (ExNext(lock, fib))
        {
            if (fib->fib_DirEntryType < 0)
            {
                /* Found at least one file */
                found = 1;
                break;
            }
        }
    }
    
    if (!found)
    {
        FreeMem(fib, sizeof(struct FileInfoBlock));
        UnLock(lock);
        TBSetError(TBERR_DIRECTORYEMPTY);
        return TBERR_DIRECTORYEMPTY;
    }
    
    FreeMem(fib, sizeof(struct FileInfoBlock));
    UnLock(lock);
    
    return TBERR_NOERROR;
}

/*
** TBValidateImageFile - Check if a specific image file exists and is valid
*/
LONG TBValidateImageFile(STRPTR imageName, ULONG size, ULONG state)
{
    STRPTR path;
    BPTR lock;
    
    if (!imageName)
    {
        TBSetError(TBERR_INVALIDNAME);
        return TBERR_INVALIDNAME;
    }
    
    path = TBGetImagePath(imageName, size, state);
    if (!path)
    {
        TBSetError(TBERR_FILENOTFOUND);
        return TBERR_FILENOTFOUND;
    }
    
    lock = Lock(path, ACCESS_READ);
    if (!lock)
    {
        FreeMem(path, (ULONG)(strlen(path) + 1));
        TBSetError(TBERR_FILENOTFOUND);
        return TBERR_FILENOTFOUND;
    }
    
    UnLock(lock);
    FreeMem(path, (ULONG)(strlen(path) + 1));
    
    return TBERR_NOERROR;
}
