/*
 * Copyright (c) 2026 amigazen project
 * SPDX-License-Identifier: BSD-2-Clause
 */

/*
** tb_error.c - Error handling for tb.lib
*/

#include "tb_private.h"
#include <proto/exec.h>

/* Global error code storage */
LONG TBLastError = TBERR_NOERROR;

/*
** TBSetError - Set the current error code
*/
VOID TBSetError(LONG error)
{
    TBLastError = error;
}

/*
** TBGetError - Get the current error code
*/
LONG TBGetError(VOID)
{
    return TBLastError;
}

/*
** TBErr - Public function to get error code
*/
LONG TBErr(VOID)
{
    return TBLastError;
}
