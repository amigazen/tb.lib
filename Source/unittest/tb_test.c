/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_test.c - Test harness for tb.lib
**
** Exercises the full tb.lib API: speedbar rows (one button per image),
** one Gadtools button (NewGadtoolsButtonFromTBImage), and one raw BitMap
** (NewBitMapFromTBImage) drawn on refresh.
*/

#include <stdio.h>
#include <string.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/exec.h>
#include <proto/utility.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <intuition/classusr.h>
#include <exec/lists.h>
#include <gadgets/speedbar.h>
#include <utility/tagitem.h>
#include <classes/requester.h>
#include <proto/speedbar.h>
#include <proto/requester.h>
#include <proto/alib.h>
#include <proto/gadtools.h>
#include <libraries/gadtools.h>

#include <libraries/tb.h>

/* Speedbar base is opened by tb.lib in TBInit() when using speedbar APIs */
extern struct Library *SpeedBarBase;

/* Requester class: define here like Insight; proto/requester.h declares RequesterBase extern */
struct Library *RequesterBase = NULL;
Class *RequesterClass = NULL;

#define BUTTONS_PER_ROW 12
#define MAX_SPEEDBAR_ROWS 32
#define GADGET_ID_GADTOOLS_BUTTON  50
#define GADGET_ID_RAW_BITMAP_AREA  51  /* not a gadget; used for doc */

/* Image name list node for scanning directory */
struct ImageNameNode
{
    struct Node inn_Node;
    STRPTR inn_Name;
};

/* Main window data - rows of speedbars, plus Gadtools button and raw BitMap row */
struct MainWindow
{
    struct Window *mw_Window;
    struct List mw_SpeedbarLists[MAX_SPEEDBAR_ROWS];  /* one list per row */
    Object *mw_SpeedbarGadgets[MAX_SPEEDBAR_ROWS];   /* one speedbar per row */
    ULONG mw_SpeedbarRowCount;
    struct List mw_ImageNameList;
    TBImageList *mw_TBImageList;
    struct Screen *mw_Screen;
    ULONG mw_ImageCount;
    UWORD mw_NextButtonID;
    /* Gadtools button (one image) - exercises NewGadtoolsButtonFromTBImage */
    APTR mw_VisualInfo;
    struct Gadget *mw_GadtoolsList;   /* head of gadtools context */
    /* Raw BitMap - exercises NewBitMapFromTBImage; not owned, do not free */
    struct BitMap *mw_RawBitmap;
    WORD mw_OtherControlsTop;        /* Y position for gadtools + raw bitmap row */
};

/* Forward declarations */
VOID ScanTBImagesDirectory(struct List *imageList, ULONG *count);
VOID FreeImageNameList(struct List *list);
struct MainWindow *OpenMainWindow(VOID);
VOID CloseMainWindow(struct MainWindow *mw);
BOOL HandleMainWindow(struct MainWindow *mw);
struct Node *CreateSpeedButtonNode(struct MainWindow *mw, STRPTR imageName, UWORD buttonID, STRPTR helpText);
static Object *CreateSpeedbarRowGadget(struct MainWindow *mw, struct List *rowList, WORD top);
static void ShowTBImagesRequester(VOID);

/*
** ScanTBImagesDirectory - Scan TBIMAGES: directory for available images
** Returns list of ImageNameNode structures
*/
VOID ScanTBImagesDirectory(struct List *imageList, ULONG *count)
{
    BPTR lock;
    struct FileInfoBlock *fib;
    struct ImageNameNode *node;
    STRPTR name;
    ULONG nameLen;
    ULONG imageCount;
    STRPTR baseName;
    ULONG baseLen;
    BOOL found;
    struct Node *checkNode;
    ULONG suffixLen;
    LONG ioError;
    BOOL lockOpened;
    
    NewList(imageList);
    imageCount = 0;
    lockOpened = FALSE;
    lock = NULL;
    fib = NULL;
    
    lock = Lock("TBIMAGES:", ACCESS_READ);
    if (!lock)
    {
        Printf("ERROR: Could not lock TBIMAGES: assign\n");
        *count = 0;
        return;
    }
    lockOpened = TRUE;
    
    fib = (struct FileInfoBlock *)AllocMem(sizeof(struct FileInfoBlock), MEMF_CLEAR);
    if (!fib)
    {
        Printf("ERROR: Could not allocate FileInfoBlock\n");
        if (lockOpened && lock != NULL)
        {
            UnLock(lock);
            lock = NULL;
            lockOpened = FALSE;
        }
        *count = 0;
        return;
    }
    
    /* Examine directory */
    if (Examine(lock, fib))
    {
        Printf("Scanning TBIMAGES: directory...\n");
        Printf("  Directory examined successfully\n");
        /* Scan for image files */
        /* Clear any previous error */
        SetIoErr(0);
        while (ExNext(lock, fib))
        {
            /* Only process files (negative DirEntryType) */
            if (fib->fib_DirEntryType < 0)
            {
                name = fib->fib_FileName;
                nameLen = (ULONG)strlen(name);
                
                /* AISS images are named like "imagename", "imagename_s", "imagename_h", "imagename_g" */
                /* or "list_imagename", "list_imagename_s", etc. */
                /* State suffixes: _s = selected, _h = hovered, _g = ghosted, no suffix = normal */
                
                /* Extract base name by removing state suffix and optional "list_" prefix */
                
                /* Check for state suffix (_s, _h, _g) */
                suffixLen = 0;
                if (nameLen >= 2)
                {
                    if (name[nameLen - 2] == '_' && 
                        (name[nameLen - 1] == 's' || name[nameLen - 1] == 'S' ||
                         name[nameLen - 1] == 'h' || name[nameLen - 1] == 'H' ||
                         name[nameLen - 1] == 'g' || name[nameLen - 1] == 'G'))
                    {
                        suffixLen = 2;
                    }
                }
                
                /* Calculate base length (remove suffix) */
                baseLen = nameLen - suffixLen;
                
                /* Remove "list_" prefix if present */
                if (baseLen > 5 && strncmp(name, "list_", 5) == 0)
                {
                    baseLen = baseLen - 5;
                    baseName = (STRPTR)AllocMem(baseLen + 1, MEMF_CLEAR);
                    if (baseName)
                    {
                        strncpy(baseName, name + 5, (size_t)baseLen);
                        baseName[baseLen] = '\0';
                    }
                }
                else
                {
                    baseName = (STRPTR)AllocMem(baseLen + 1, MEMF_CLEAR);
                    if (baseName)
                    {
                        strncpy(baseName, name, (size_t)baseLen);
                        baseName[baseLen] = '\0';
                    }
                }
                
                if (baseName)
                {
                    /* Check if we already have this image name */
                    found = FALSE;
                    checkNode = imageList->lh_Head;
                    while (checkNode->ln_Succ != NULL)
                    {
                        struct ImageNameNode *check;
                        check = (struct ImageNameNode *)checkNode;
                        if (check->inn_Name && 
                            strcmp(check->inn_Name, baseName) == 0)
                        {
                            found = TRUE;
                            break;
                        }
                        checkNode = checkNode->ln_Succ;
                    }
                    
                    if (!found)
                    {
                        /* Create new node */
                        node = (struct ImageNameNode *)
                            AllocMem(sizeof(struct ImageNameNode), MEMF_CLEAR);
                        if (node)
                        {
                            /* Initialize node structure */
                            node->inn_Node.ln_Succ = NULL;
                            node->inn_Node.ln_Pred = NULL;
                            node->inn_Node.ln_Type = 0;
                            node->inn_Node.ln_Pri = 0;
                            node->inn_Node.ln_Name = baseName;
                            node->inn_Name = baseName;
                            AddTail(imageList, (struct Node *)node);
                            imageCount++;
                            Printf("    Added image: %s (from %s)\n", baseName, name);
                        }
                        else
                        {
                            FreeMem(baseName, baseLen + 1);
                        }
                    }
                    else
                    {
                        FreeMem(baseName, baseLen + 1);
                    }
                }
            }
        }
        
        /* Check if ExNext loop ended due to error */
        ioError = IoErr();
        if (ioError != 0)
        {
            Printf("WARNING: ExNext() error during scan: %ld\n", ioError);
        }
    }
    else
    {
        Printf("ERROR: Examine() failed on TBIMAGES: (error: %ld)\n", IoErr());
    }
    
    /* Free FileInfoBlock */
    if (fib)
    {
        FreeMem(fib, sizeof(struct FileInfoBlock));
        fib = NULL;
    }
    
    /* Unlock only if we successfully locked */
    if (lockOpened && lock != NULL)
    {
        UnLock(lock);
        lock = NULL;
        lockOpened = FALSE;
    }
    
    Printf("Total images found: %lu\n", imageCount);
    *count = imageCount;
}

/*
** FreeImageNameList - Free all nodes in image name list
*/
VOID FreeImageNameList(struct List *list)
{
    struct Node *node;
    struct Node *next;
    struct ImageNameNode *inn;
    
    node = list->lh_Head;
    while (node->ln_Succ != NULL)
    {
        next = node->ln_Succ;
        inn = (struct ImageNameNode *)node;
        if (inn && inn->inn_Name)
        {
            FreeMem(inn->inn_Name, (ULONG)(strlen(inn->inn_Name) + 1));
        }
        if (inn)
        {
            FreeMem(inn, sizeof(struct ImageNameNode));
        }
        node = next;
    }
}

/*
** CreateSpeedButtonNode - Create a speedbar button node from TB image
*/
struct Node *CreateSpeedButtonNode(struct MainWindow *mw, STRPTR imageName, UWORD buttonID, STRPTR helpText)
{
    struct Node *buttonNode;
    TBImage *tbImage;
    STRPTR help;

    if (!mw || !imageName || !mw->mw_TBImageList)
        return NULL;
    /* SBNA_Help is stored by the speedbar; use stable helpText if provided, else imageName */
    help = (helpText != NULL) ? helpText : imageName;
    /* Get TBImage from the image list */
    Printf("DEBUG: CreateSpeedButtonNode: imageName='%s' (buttonID=%u) calling GetTBImageFromList\n",
           imageName, buttonID);
    tbImage = GetTBImageFromList(mw->mw_TBImageList, imageName);
    Printf("DEBUG: CreateSpeedButtonNode: GetTBImageFromList('%s') returned tbImage=%08lX\n",
           imageName, (unsigned long)tbImage);
    if (!tbImage)
    {
        Printf("ERROR: CreateSpeedButtonNode: GetTBImageFromList failed for '%s'\n", imageName);
        return NULL;
    }
    /* Use TB library helper function to create speedbar button node; help must stay valid for node life */
    buttonNode = NewSpeedButtonNodeFromTBImage(tbImage, TBA_Size24, buttonID, help, NULL, NULL);
    if (!buttonNode)
    {
        Printf("ERROR: CreateSpeedButtonNode: NewSpeedButtonNodeFromTBImage failed for '%s' (error: %ld)\n", 
               imageName, TBErr());
        return NULL;
    }
    
    return buttonNode;
}

/*
** GetImageNameByIndex - Resolve image name by list index from ImageNameList.
** Avoids using listview node content (ln_Name) which may be modified by the listview.
** Returns TRUE if index valid and name copied into buf, FALSE otherwise.
*/
BOOL GetImageNameByIndex(struct MainWindow *mw, UWORD index, char *buf, ULONG bufSize)
{
    struct Node *node;
    ULONG i;
    struct ImageNameNode *inn;
    
    if (!mw || !buf || bufSize == 0)
        return FALSE;
    buf[0] = '\0';
    Printf("DEBUG: GetImageNameByIndex: index=%u list lh_Head=%08lX\n",
           index, (unsigned long)mw->mw_ImageNameList.lh_Head);
    node = mw->mw_ImageNameList.lh_Head;
    i = 0;
    while (node->ln_Succ && i < (ULONG)index)
    {
        node = node->ln_Succ;
        i++;
    }
    if (!node->ln_Succ || i != (ULONG)index)
    {
        Printf("DEBUG: GetImageNameByIndex: index %u not found (i=%lu node->ln_Succ=%08lX)\n",
               index, i, (unsigned long)(node ? node->ln_Succ : NULL));
        return FALSE;
    }
    inn = (struct ImageNameNode *)node;
    if (!inn || !inn->inn_Name)
    {
        Printf("DEBUG: GetImageNameByIndex: node %08lX inn=%08lX inn_Name=%08lX\n",
               (unsigned long)node, (unsigned long)inn, (unsigned long)(inn ? inn->inn_Name : NULL));
        return FALSE;
    }
    strncpy(buf, inn->inn_Name, bufSize - 1);
    buf[bufSize - 1] = '\0';
    Printf("DEBUG: GetImageNameByIndex: index=%u -> node=%08lX inn_Name='%s' buf='%s'\n",
           index, (unsigned long)node, inn->inn_Name, buf);
    return TRUE;
}

/*
** CreateSpeedbarRowGadget - Create one row of speedbar (up to BUTTONS_PER_ROW buttons).
*/
static Object *CreateSpeedbarRowGadget(struct MainWindow *mw, struct List *rowList, WORD top)
{
    if (!mw || !mw->mw_Window || !rowList)
        return NULL;
    return NewObject(SPEEDBAR_GetClass(), NULL,
                     GA_ID, 1,
                     GA_Left, mw->mw_Window->BorderLeft + 5,
                     GA_Top, top,
                     GA_RelWidth, -(LONG)(mw->mw_Window->BorderLeft + mw->mw_Window->BorderRight + 10),
                     GA_Height, 32,
                     GA_RelVerify, TRUE,
                     SPEEDBAR_Orientation, SBORIENT_HORIZ,
                     SPEEDBAR_Buttons, rowList,
                     SPEEDBAR_Window, mw->mw_Window,
                     TAG_DONE);
}

/*
** ShowTBImagesRequester - Show requester.class error when TBIMAGES: not set or AISS not installed
*/
static void ShowTBImagesRequester(VOID)
{
    Object *reqobj;

    if (RequesterClass != NULL)
    {
        reqobj = NewObject(RequesterClass, NULL,
                           REQ_TitleText, "TBImages",
                           REQ_BodyText, "TBImages: not set or AISS not installed",
                           REQ_Type, REQTYPE_INFO,
                           REQ_GadgetText, "OK",
                           REQ_Image, REQIMAGE_ERROR,
                           TAG_END);
        if (reqobj != NULL)
        {
            DoMethod(reqobj, RM_OPENREQ, NULL, 0L, NULL, TAG_DONE);
            DisposeObject(reqobj);
        }
    }
    else
    {
        Printf("ERROR: TBImages: not set or AISS not installed\n");
    }
}

/*
** OpenMainWindow - Open window with listview and speedbar gadgets
*/
struct MainWindow *OpenMainWindow(VOID)
{
    struct MainWindow *mw;
    struct Screen *screen;
    struct Node *node;
    struct ImageNameNode *inn;
    struct ImageNameNode *firstInn;
    struct TagItem tags[10];
    ULONG tagCount;
    TBImage *firstImage;
    struct Gadget *gadtoolsButton;
    
    mw = (struct MainWindow *)AllocMem(sizeof(struct MainWindow), MEMF_CLEAR);
    if (!mw)
        return NULL;
    
    NewList(&mw->mw_ImageNameList);
    mw->mw_ImageCount = 0;
    mw->mw_NextButtonID = 100;
    mw->mw_SpeedbarRowCount = 0;
    mw->mw_TBImageList = NULL;
    mw->mw_VisualInfo = NULL;
    mw->mw_GadtoolsList = NULL;
    mw->mw_RawBitmap = NULL;
    mw->mw_OtherControlsTop = 0;
    
    if (TBImagesExists() != TBERR_NOERROR)
    {
        ShowTBImagesRequester();
        FreeMem(mw, sizeof(struct MainWindow));
        return NULL;
    }
    
    /* Scan for available images */
    ScanTBImagesDirectory(&mw->mw_ImageNameList, &mw->mw_ImageCount);
    
    if (mw->mw_ImageCount == 0)
    {
        ShowTBImagesRequester();
        FreeImageNameList(&mw->mw_ImageNameList);
        FreeMem(mw, sizeof(struct MainWindow));
        return NULL;
    }
    
    Printf("Found %lu images in TBIMAGES: directory\n", mw->mw_ImageCount);
    
    screen = LockPubScreen(NULL);
    if (!screen)
    {
        Printf("ERROR: Could not lock public screen\n");
        FreeImageNameList(&mw->mw_ImageNameList);
        FreeMem(mw, sizeof(struct MainWindow));
        return NULL;
    }
    mw->mw_Screen = screen;
    
    /* Create TBImageList for speedbar */
    tagCount = 0;
    tags[tagCount].ti_Tag = TBA_SizeMask;
    tags[tagCount].ti_Data = TBA_Size24;
    tagCount++;
    tags[tagCount].ti_Tag = TAG_DONE;
    
    mw->mw_TBImageList = NewTBImageList(screen, PRECISION_ICON, tags);
    if (!mw->mw_TBImageList)
    {
        Printf("ERROR: NewTBImageList failed (error: %ld)\n", TBErr());
        UnlockPubScreen(NULL, screen);
        FreeImageNameList(&mw->mw_ImageNameList);
        FreeMem(mw, sizeof(struct MainWindow));
        return NULL;
    }
    
    /* Add every image to TBImageList so all can appear as speedbar buttons */
    node = mw->mw_ImageNameList.lh_Head;
    while (node->ln_Succ != NULL)
    {
        inn = (struct ImageNameNode *)node;
        if (inn && inn->inn_Name)
        {
            if (!AddTBImageToList(mw->mw_TBImageList, inn->inn_Name))
                Printf("WARNING: AddTBImageToList failed for '%s'\n", inn->inn_Name);
        }
        node = node->ln_Succ;
    }
    
    /* Open window */
    mw->mw_Window = OpenWindowTags(NULL,
                                   WA_Left, 50,
                                   WA_Top, 50,
                                   WA_Width, 400,
                                   WA_Height, 400,
                                   WA_IDCMP, IDCMP_GADGETUP | IDCMP_CLOSEWINDOW | IDCMP_REFRESHWINDOW,
                                   WA_Flags, WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_ACTIVATE | WFLG_SMART_REFRESH,
                                   WA_Title, (STRPTR)"tb.lib test - AISS",
                                   WA_PubScreen, screen,
                                   WA_Activate, TRUE,
                                   WA_MinWidth, 300,
                                   WA_MinHeight, 200,
                                   WA_MaxWidth, 800,
                                   WA_MaxHeight, 600,
                                   TAG_DONE);
    if (!mw->mw_Window)
    {
        Printf("ERROR: Could not open window (error code: %ld)\n", IoErr());
        DisposeTBImageList(mw->mw_TBImageList);
        UnlockPubScreen(NULL, screen);
        FreeImageNameList(&mw->mw_ImageNameList);
        FreeMem(mw, sizeof(struct MainWindow));
        return NULL;
    }
    
    /* Build rows of speedbars (8 buttons per row). Each row gets its own list and gadget. */
    {
        ULONG row;
        ULONG col;
        ULONG rowTop;
        struct Node *buttonNode;
        struct Node *next;
        Object *rowGadget;

        node = mw->mw_ImageNameList.lh_Head;
        row = 0;
        col = 0;
        NewList(&mw->mw_SpeedbarLists[row]);
        while (node->ln_Succ != NULL && row < MAX_SPEEDBAR_ROWS)
        {
            inn = (struct ImageNameNode *)node;
            if (inn && inn->inn_Name)
            {
                buttonNode = CreateSpeedButtonNode(mw, inn->inn_Name, mw->mw_NextButtonID++, inn->inn_Name);
                if (buttonNode)
                    AddTail(&mw->mw_SpeedbarLists[row], buttonNode);
                col++;
                if (col >= BUTTONS_PER_ROW)
                {
                    rowTop = (ULONG)(mw->mw_Window->BorderTop + 5 + (LONG)row * 32);
                    rowGadget = CreateSpeedbarRowGadget(mw, &mw->mw_SpeedbarLists[row], (WORD)rowTop);
                    if (!rowGadget)
                    {
                        node = mw->mw_SpeedbarLists[row].lh_Head;
                        while (node->ln_Succ != NULL)
                        {
                            next = node->ln_Succ;
                            FreeSpeedButtonNode(node);
                            node = next;
                        }
                        break;
                    }
                    mw->mw_SpeedbarGadgets[row] = rowGadget;
                    row++;
                    if (row >= MAX_SPEEDBAR_ROWS)
                        break;
                    NewList(&mw->mw_SpeedbarLists[row]);
                    col = 0;
                }
            }
            node = node->ln_Succ;
        }
        if (col > 0)
        {
            rowTop = (ULONG)(mw->mw_Window->BorderTop + 5 + (LONG)row * 32);
            rowGadget = CreateSpeedbarRowGadget(mw, &mw->mw_SpeedbarLists[row], (WORD)rowTop);
            if (rowGadget)
            {
                mw->mw_SpeedbarGadgets[row] = rowGadget;
                row++;
            }
            else
            {
                node = mw->mw_SpeedbarLists[row].lh_Head;
                while (node->ln_Succ != NULL)
                {
                    next = node->ln_Succ;
                    FreeSpeedButtonNode(node);
                    node = next;
                }
            }
        }
        mw->mw_SpeedbarRowCount = row;
    }
    
    /* Add speedbar row gadgets to window */
    {
        ULONG r;
        for (r = 0; r < mw->mw_SpeedbarRowCount; r++)
        {
            if (mw->mw_SpeedbarGadgets[r])
                AddGList(mw->mw_Window, (struct Gadget *)mw->mw_SpeedbarGadgets[r], 0, -1, NULL);
        }
        for (r = 0; r < mw->mw_SpeedbarRowCount; r++)
        {
            if (mw->mw_SpeedbarGadgets[r])
                RefreshGList((struct Gadget *)mw->mw_SpeedbarGadgets[r], mw->mw_Window, NULL, -1);
        }
    }
    
    /* Row below speedbars: one Gadtools button (NewGadtoolsButtonFromTBImage) + raw BitMap (NewBitMapFromTBImage) */
    mw->mw_OtherControlsTop = (WORD)(mw->mw_Window->BorderTop + 5 + (LONG)mw->mw_SpeedbarRowCount * 32);
    {
        firstInn = (struct ImageNameNode *)mw->mw_ImageNameList.lh_Head->ln_Succ;
        if (firstInn && firstInn->inn_Name)
        {
            firstImage = GetTBImageFromList(mw->mw_TBImageList, firstInn->inn_Name);
            if (firstImage)
            {
                mw->mw_VisualInfo = GetVisualInfo(mw->mw_Screen, TAG_DONE);
                if (mw->mw_VisualInfo)
                {
                    CreateContext(&mw->mw_GadtoolsList);
                    gadtoolsButton = NewGadtoolsButtonFromTBImage(firstImage, TBA_Size24,
                                                                  mw->mw_GadtoolsList,
                                                                  GADGET_ID_GADTOOLS_BUTTON,
                                                                  (WORD)(mw->mw_Window->BorderLeft + 5),
                                                                  mw->mw_OtherControlsTop,
                                                                  24, 24,
                                                                  mw->mw_VisualInfo, NULL);
                    if (gadtoolsButton)
                    {
                        AddGList(mw->mw_Window, mw->mw_GadtoolsList, -1, -1, NULL);
                        RefreshGList(mw->mw_GadtoolsList, mw->mw_Window, NULL, -1);
                    }
                }
                mw->mw_RawBitmap = NewBitMapFromTBImage(firstImage, TBA_Size24,
                                                        TB_STATE_NORMAL, FALSE);
            }
        }
    }
    
    UnlockPubScreen(NULL, screen);
    
    Printf("Main window opened with %lu images\n", mw->mw_ImageCount);
    
    return mw;
}

/*
** CloseMainWindow - Close main window and free resources
*/
VOID CloseMainWindow(struct MainWindow *mw)
{
    struct Node *node;
    struct Node *next;
    
    if (!mw)
        return;
    
    /* Remove gadgets before closing window */
    if (mw->mw_Window)
    {
        ULONG rr;
        if (mw->mw_GadtoolsList)
        {
            RemoveGList(mw->mw_Window, mw->mw_GadtoolsList, -1);
            FreeGadgets(mw->mw_GadtoolsList);
            mw->mw_GadtoolsList = NULL;
        }
        for (rr = 0; rr < mw->mw_SpeedbarRowCount; rr++)
        {
            if (mw->mw_SpeedbarGadgets[rr])
            {
                RemoveGList(mw->mw_Window, (struct Gadget *)mw->mw_SpeedbarGadgets[rr], -1);
            }
        }
        CloseWindow(mw->mw_Window);
        mw->mw_Window = NULL;
    }
    if (mw->mw_VisualInfo)
    {
        FreeVisualInfo(mw->mw_VisualInfo);
        mw->mw_VisualInfo = NULL;
    }
    mw->mw_RawBitmap = NULL;  /* owned by TBImage, do not free */
    
    /* Dispose each speedbar row and free its button nodes */
    {
        ULONG rr;
        for (rr = 0; rr < mw->mw_SpeedbarRowCount; rr++)
        {
            if (mw->mw_SpeedbarGadgets[rr])
            {
                DisposeObject(mw->mw_SpeedbarGadgets[rr]);
                mw->mw_SpeedbarGadgets[rr] = NULL;
            }
            node = mw->mw_SpeedbarLists[rr].lh_Head;
            while (node->ln_Succ != NULL)
            {
                next = node->ln_Succ;
                FreeSpeedButtonNode(node);
                node = next;
            }
        }
    }
    
    /* Free TBImageList */
    if (mw->mw_TBImageList)
    {
        DisposeTBImageList(mw->mw_TBImageList);
        mw->mw_TBImageList = NULL;
    }
    
    /* Free image name list */
    FreeImageNameList(&mw->mw_ImageNameList);
    
    /* Unlock screen if locked */
    if (mw->mw_Screen)
    {
        UnlockPubScreen(NULL, mw->mw_Screen);
        mw->mw_Screen = NULL;
    }
    
    /* Free the structure */
    FreeMem(mw, sizeof(struct MainWindow));
}

/*
** HandleMainWindow - Handle events in main window
** Updates speedbar dynamically when listview items are selected/deselected
*/
BOOL HandleMainWindow(struct MainWindow *mw)
{
    struct IntuiMessage *msg;
    struct IntuiMessage msgCopy;
    BOOL done;
    ULONG class;
    ULONG rr;
    struct Gadget *gadget;
    UWORD gadgetID;

    done = FALSE;

    while (!done)
    {
        WaitPort(mw->mw_Window->UserPort);
        
        while ((msg = (struct IntuiMessage *)GetMsg(mw->mw_Window->UserPort)))
        {
            CopyMem((char *)msg, (char *)&msgCopy, (long)sizeof(struct IntuiMessage));
            ReplyMsg((struct Message *)msg);
            class = msgCopy.Class;
            
            if (class == IDCMP_CLOSEWINDOW)
                done = TRUE;
            else if (class == IDCMP_REFRESHWINDOW)
            {
                BeginRefresh(mw->mw_Window);
                if (mw->mw_RawBitmap)
                {
                    BltBitMap(mw->mw_RawBitmap, 0, 0,
                              mw->mw_Window->RPort,
                              mw->mw_Window->BorderLeft + 5 + 24 + 10,
                              mw->mw_OtherControlsTop, 24, 24, 0xC0);
                }
                EndRefresh(mw->mw_Window, TRUE);
            }
            else if (class == IDCMP_GADGETUP)
            {
                gadget = (struct Gadget *)msgCopy.IAddress;
                if (gadget && mw->mw_Window)
                {
                    gadgetID = gadget->GadgetID;
                    if (gadgetID == GADGET_ID_GADTOOLS_BUTTON)
                    {
                        SetWindowTitles(mw->mw_Window,
                                        (STRPTR)"tb.lib test - Gadtools button pressed",
                                        (STRPTR)NULL);
                    }
                    else
                    {
                        for (rr = 0; rr < mw->mw_SpeedbarRowCount; rr++)
                        {
                            if (mw->mw_SpeedbarGadgets[rr] && gadget == (struct Gadget *)mw->mw_SpeedbarGadgets[rr])
                            {
                                SetWindowTitles(mw->mw_Window,
                                                (STRPTR)"tb.lib test - AISS",
                                                (STRPTR)NULL);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    
    return TRUE;
}

/*
** Main test program
*/
int main(int argc, char **argv)
{
    struct MainWindow *mw;
    
    /* Initialize tb.lib - it will open all required libraries */
    TBInit();
    
    RequesterBase = OpenLibrary("requester.class", 47);
    if (RequesterBase != NULL)
    {
        RequesterClass = REQUESTER_GetClass();
        if (RequesterClass == NULL)
        {
            CloseLibrary((struct Library *)RequesterBase);
            RequesterBase = NULL;
        }
    }
    
    /* TBInit() opens libraries required by tb.lib (e.g. for speedbar) */
    
    /* Open main window */
    mw = OpenMainWindow();
    if (!mw)
    {
        Printf("ERROR: Could not open main window\n");
        if (RequesterClass != NULL)
            RequesterClass = NULL;
        if (RequesterBase != NULL)
        {
            CloseLibrary((struct Library *)RequesterBase);
            RequesterBase = NULL;
        }
        TBExit();
        return 22;
    }
    
    /* Handle main window events */
    HandleMainWindow(mw);
    
    /* Close main window */
    CloseMainWindow(mw);
    
    if (RequesterClass != NULL)
        RequesterClass = NULL;
    if (RequesterBase != NULL)
    {
        CloseLibrary((struct Library *)RequesterBase);
        RequesterBase = NULL;
    }
    
    /* TBExit() closes tb.lib and any libraries it opened */
    TBExit();
    
    return 0;
}
