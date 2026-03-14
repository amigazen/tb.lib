/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_toolbar_test.c - Test harness for CreateToolbarFromTBImageList()
**
** Usage: tb_toolbar_test <AISS_name> [AISS_name ...]
** Opens a window with a toolbar of image buttons built from the given
** AISS image names. TBIMAGES: must be set. Click a button to see its ID
** in the window title; close window to exit.
*/

#include <stdio.h>
#include <string.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/exec.h>
#include <proto/gadtools.h>
#include <intuition/intuition.h>
#include <utility/tagitem.h>
#include <classes/requester.h>
#include <proto/requester.h>
#include <libraries/gadtools.h>

#include <libraries/tb.h>

struct Library *RequesterBase = NULL;
Class *RequesterClass = NULL;

static void ShowTBImagesRequester(void);

/*
** ShowTBImagesRequester - Show requester when TBIMAGES: not set or AISS not installed
*/
static void ShowTBImagesRequester(void)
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

int main(int argc, char **argv)
{
    struct Screen *screen;
    struct Window *window;
    APTR vi;
    TBImageList *imageList;
    struct Gadget *glist;
    struct TagItem tags[4];
    ULONG tagCount;
    ULONG count;
    struct IntuiMessage *msg;
    struct IntuiMessage msgCopy;
    int done;
    WORD left;
    WORD top;
    char buf[80];

    if (argc < 2)
    {
        Printf("Usage: %s <AISS_name> [AISS_name ...]\n", argv[0] ? argv[0] : "tb_toolbar_test");
        Printf("Example: %s save open quit\n", argv[0] ? argv[0] : "tb_toolbar_test");
        return 1;
    }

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

    if (TBImagesExists() != TBERR_NOERROR)
    {
        ShowTBImagesRequester();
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

    screen = LockPubScreen(NULL);
    if (!screen)
    {
        Printf("ERROR: Could not lock public screen\n");
        if (RequesterBase != NULL)
            CloseLibrary((struct Library *)RequesterBase);
        TBExit();
        return 23;
    }

    tagCount = 0;
    tags[tagCount].ti_Tag = TBA_SizeMask;
    tags[tagCount].ti_Data = TBA_Size24;
    tagCount++;
    tags[tagCount].ti_Tag = TAG_DONE;

    imageList = NewTBImageList(screen, PRECISION_ICON, (struct TagItem *)tags);
    if (!imageList)
    {
        Printf("ERROR: NewTBImageList failed (error: %ld)\n", TBErr());
        UnlockPubScreen(NULL, screen);
        if (RequesterBase != NULL)
            CloseLibrary((struct Library *)RequesterBase);
        TBExit();
        return 24;
    }

    count = (ULONG)(argc - 1);
    while (count > 0)
    {
        if (!AddTBImageToList(imageList, argv[argc - (int)count]))
        {
            Printf("WARNING: AddTBImageToList failed for '%s'\n", argv[argc - (int)count]);
        }
        count--;
    }
    count = (ULONG)(argc - 1);

    vi = GetVisualInfo(screen, TAG_DONE);
    if (!vi)
    {
        Printf("ERROR: GetVisualInfo failed\n");
        DisposeTBImageList(imageList);
        UnlockPubScreen(NULL, screen);
        if (RequesterBase != NULL)
            CloseLibrary((struct Library *)RequesterBase);
        TBExit();
        return 25;
    }

    window = OpenWindowTags(NULL,
                            WA_Left, 80,
                            WA_Top, 80,
                            WA_Width, 400,
                            WA_Height, 80,
                            WA_IDCMP, IDCMP_GADGETUP | IDCMP_CLOSEWINDOW | IDCMP_REFRESHWINDOW,
                            WA_Flags, WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_ACTIVATE | WFLG_SMART_REFRESH,
                            WA_Title, (STRPTR)"tb.lib toolbar test - click a button",
                            WA_PubScreen, screen,
                            WA_Activate, TRUE,
                            TAG_DONE);
    if (!window)
    {
        Printf("ERROR: OpenWindow failed\n");
        FreeVisualInfo(vi);
        DisposeTBImageList(imageList);
        UnlockPubScreen(NULL, screen);
        if (RequesterBase != NULL)
            CloseLibrary((struct Library *)RequesterBase);
        TBExit();
        return 26;
    }

    left = (WORD)(window->BorderLeft + 5);
    top = (WORD)(window->BorderTop + 5);
    glist = NULL;
    if (!CreateToolbarFromTBImageList(imageList, (STRPTR *)&argv[1], count,
                                      &glist, vi, 1, left, top,
                                      TBA_Size24, 2, NULL))
    {
        Printf("ERROR: CreateToolbarFromTBImageList failed (error: %ld)\n", TBErr());
        CloseWindow(window);
        FreeVisualInfo(vi);
        DisposeTBImageList(imageList);
        UnlockPubScreen(NULL, screen);
        if (RequesterBase != NULL)
            CloseLibrary((struct Library *)RequesterBase);
        TBExit();
        return 27;
    }

    AddGList(window, glist, -1, -1, NULL);
    RefreshGList(glist, window, NULL, -1);

    done = 0;
    while (!done)
    {
        WaitPort(window->UserPort);
        while ((msg = (struct IntuiMessage *)GetMsg(window->UserPort)))
        {
            CopyMem((char *)msg, (char *)&msgCopy, (long)sizeof(struct IntuiMessage));
            ReplyMsg((struct Message *)msg);

            if (msgCopy.Class == IDCMP_CLOSEWINDOW)
                done = 1;
            else if (msgCopy.Class == IDCMP_REFRESHWINDOW)
            {
                BeginRefresh(window);
                EndRefresh(window, TRUE);
            }
            else if (msgCopy.Class == IDCMP_GADGETUP)
            {
                sprintf(buf, "Toolbar test - button ID %ld", (long)((struct Gadget *)msgCopy.IAddress)->GadgetID);
                SetWindowTitles(window, (STRPTR)buf, (STRPTR)NULL);
            }
        }
    }

    RemoveGList(window, glist, -1);
    FreeGadgets(glist);
    CloseWindow(window);
    FreeVisualInfo(vi);
    DisposeTBImageList(imageList);
    UnlockPubScreen(NULL, screen);

    if (RequesterClass != NULL)
        RequesterClass = NULL;
    if (RequesterBase != NULL)
    {
        CloseLibrary((struct Library *)RequesterBase);
        RequesterBase = NULL;
    }
    TBExit();

    return 0;
}
