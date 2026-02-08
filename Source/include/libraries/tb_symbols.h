/*
** tb_symbols.h - Standard AISS image symbol names for tb.lib
**
** Copyright (c) 2026 amigazen project
** SPDX-License-Identifier: BSD-2-Clause
**
** Compile-time constants for the standard AISS image set so callers can 
** use NewTBImage(TB_SYM_SAVE, ...) instead of literal strings.
*/

#ifndef TB_SYMBOLS_H
#define TB_SYMBOLS_H

/* Actions / commands */
#define TB_SYM_CANCEL        "cancel"
#define TB_SYM_CLOSE         "close"
#define TB_SYM_CLOSEALL      "closeall"
#define TB_SYM_DELETE        "delete"
#define TB_SYM_EDIT          "edit"
#define TB_SYM_EXPORT        "export"
#define TB_SYM_IMPORT        "import"
#define TB_SYM_MOVE          "move"
#define TB_SYM_NEW           "new"
#define TB_SYM_OFF           "off"
#define TB_SYM_OK            "ok"
#define TB_SYM_OPEN          "open"
#define TB_SYM_PASTE         "paste"
#define TB_SYM_PREFS         "prefs"
#define TB_SYM_PRINT         "print"
#define TB_SYM_QUIT          "quit"
#define TB_SYM_REDO          "redo"
#define TB_SYM_REMOVE        "remove"
#define TB_SYM_RENAME        "rename"
#define TB_SYM_REPORT        "report"
#define TB_SYM_SAVE          "save"
#define TB_SYM_SAVEALL       "saveall"
#define TB_SYM_SAVEAS        "saveas"
#define TB_SYM_SEARCH        "search"
#define TB_SYM_SELECT        "select"
#define TB_SYM_SHOW          "show"
#define TB_SYM_STOP          "stop"
#define TB_SYM_SYNC          "sync"
#define TB_SYM_UNDO          "undo"
#define TB_SYM_UPDATE        "update"
#define TB_SYM_WARNING       "warning"

/* Alignment */
#define TB_SYM_ALIGN_BOTTOM   "align_bottom"
#define TB_SYM_ALIGN_CENTER  "align_center"
#define TB_SYM_ALIGN_JUSTIFIED "align_justified"
#define TB_SYM_ALIGN_RIGHT   "align_right"

/* Assign / locations */
#define TB_SYM_ASSIGN        "assign"
#define TB_SYM_ASSIGNADD     "assignadd"
#define TB_SYM_ASSIGNREMOVE  "assignremove"
#define TB_SYM_DRAWER        "drawer"
#define TB_SYM_HOME          "home"
#define TB_SYM_NEWDRAWER     "newdrawer"
#define TB_SYM_PARENT        "parent"
#define TB_SYM_RESTOREBUTTON "restorebutton"

/* Calendar */
#define TB_SYM_CALADD        "caladd"
#define TB_SYM_CALDAY        "calday"
#define TB_SYM_CALMONTH      "calmonth"
#define TB_SYM_CALMULTIWEEK  "calmultiweek"
#define TB_SYM_CALREMOVE     "calremove"
#define TB_SYM_CALTODAY      "caltoday"
#define TB_SYM_CALTWO        "caltwo"
#define TB_SYM_CALWEEK       "calweek"
#define TB_SYM_CALWORK       "calwork"

/* Font */
#define TB_SYM_FONT_BOLD     "font_bold"
#define TB_SYM_FONT_ITALIC   "font_italic"
#define TB_SYM_FONT_NORMAL   "font_normal"

/* Navigation */
#define TB_SYM_NAV_NORTH     "nav_north"
#define TB_SYM_NAV_SOUTH     "nav_south"
#define TB_SYM_NAV_WEST      "nav_west"

/* Objects / devices */
#define TB_SYM_FILE         "file"
#define TB_SYM_HARDDISK     "harddisk"
#define TB_SYM_INTERNET     "internet"
#define TB_SYM_PROTECT      "protect"
#define TB_SYM_PROTECTDRIVE "protectdrive"
#define TB_SYM_PROTECTFILE  "protectfile"
#define TB_SYM_PROTECTINTERNET "protectinternet"
#define TB_SYM_RAMDISK      "ramdisk"

/* Sort / view */
#define TB_SYM_MOVEFILE     "movefile"
#define TB_SYM_PREVIEW      "preview"
#define TB_SYM_RESETTODEFAULT "resettodefault"
#define TB_SYM_REVERSE      "reverse"
#define TB_SYM_SNAPSHOT     "snapshot"
#define TB_SYM_SORTDOWN     "sortdown"
#define TB_SYM_SORTUP       "sortup"
#define TB_SYM_STARTUP      "startup"
#define TB_SYM_ZOOM_OUT     "zoom_out"

/* Social / misc */
#define TB_SYM_FAVOURITESADD "favouritesadd"
#define TB_SYM_TWEET        "tweet"
#define TB_SYM_TWEETREMOVE  "tweetremove"

#endif /* TB_SYMBOLS_H */
