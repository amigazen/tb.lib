# tb.lib

tb.lib is a static link library for AmigaOS 3.x that loads AISS (Amiga Image Storage System) artwork by logical name and creates BitMaps, BitmapImage BOOPSI objects, speedbar.gadget button rows, GadTools image buttons, or a GList button bar, managing the loading of PNG files and construction of system objects.

## About tb.lib

Applications pass identifiers such as `save`, `copy`, or `align_bottom` (as defined by AISS). The library resolves those names under the `TBIMAGES:` assign, loads through the system datatype stack (PNG in the Glowicons-style palette), validates the assign and directory up front, and exposes a single error channel (`TBErr`) using Amiga negative error conventions. `TBImage` and `TBImageList` are opaque types: only the published entry points may be used.

### Key Features

- **AISS-aware loading** - Maps logical names to on-disk AISS layout (normal, selected, hovered, ghosted variants and optional `list_` prefixes per AISS documentation).
- **Multiple UI outputs** - BitMaps for custom drawing, BitmapImage objects for Intuition gadgets, speedbar nodes and complete speedbar gadgets, single GadTools `GENERIC_KIND` image buttons, and `CreateToolbarFromTBImageList()` for a row of GadTools buttons without speedbar.gadget.
- **Per-process cache** - `TBImage` instances are cached with reference counting; repeated requests for the same name, screen, precision, and size mask share one object.
- **Lazy lists** - `TBImageList` can register names up front (`TBA_ImageNames` or `AddTBImageToList()`); images instantiate when first needed (e.g. `GetTBImageFromList()` or speedbar construction).
- **Sizing and scaling** - `TBA_SizeMask` selects 24, 16, 32, or 256 pixel forms when available; missing sizes can be satisfied by scaling from the nearest loaded size.
- **Safe environment checks** - `TBImagesExists()` checks `TBIMAGES:` without triggering a system volume requester (`pr_WindowPtr = (struct Window *)-1` during lock where appropriate).

## Environment and conventions

- **`TBIMAGES:`** must be assigned to a valid directory containing AISS artwork. Install AISS packages (for example AISSClassic) and set the assign as documented with that distribution.
- **Image names** must match AISS identifier rules; see AISSClassic documentation for the authoritative name list.
- **Precision** follows `PRECISION_*` in `<graphics/view.h>` (e.g. `PRECISION_ICON`, `PRECISION_IMAGE`, `PRECISION_EXACT`).
- **States** - `TB_STATE_NORMAL`, `TB_STATE_GHOSTED`, `TB_STATE_HOVERED`, `TB_STATE_SELECTED`.
- **Lifetime** - `TBInit()` opens required libraries and primes the cache; `TBExit()` disposes cached images and closes bases. Some calls initialize implicitly on first use, but explicit `TBInit()` / `TBExit()` at program start and end is recommended. The library is a static archive only (not a `.library` shared module).

## API overview

| Area | Functions |
|------|-----------|
| Single image | `NewTBImage`, `DisposeTBImage`, `GetTBImageName` |
| BitMaps | `NewBitMapFromTBImage`, `FreeBitMapFromTBImage` |
| BitmapImage class | `NewBitmapImageFromTBImage` |
| Speedbar | `NewSpeedButtonNodeFromTBImage`, `NewSpeedBarFromTBImageList` |
| GadTools | `NewGadtoolsButtonFromTBImage`, `CreateToolbarFromTBImageList` |
| Lists | `NewTBImageList`, `DisposeTBImageList`, `AddTBImageToList`, `GetTBImageFromList`, `GetAllBitMapsFromTBImageList`, `GetAllBitmapImagesFromTBImageList` |
| Diagnostics / init | `TBErr`, `TBImagesExists`, `TBInit`, `TBExit` |

Full Autodoc-style reference (synopsis, inputs, examples, notes): `SDK/doc/tb.doc`.

## Error codes (`TBErr`)

Typical codes include `TBERR_NOMEM`, `TBERR_ASSIGNNOTFOUND`, `TBERR_DIRECTORYEMPTY`, `TBERR_DIRECTORYINVALID`, `TBERR_FILENOTFOUND`, `TBERR_INVALIDIMAGE`, `TBERR_INVALIDSCREEN`, and `TBERR_INVALIDNAME`. Success is `TBERR_NOERROR` (0). After a failing call that returns `NULL` or `FALSE`, read `TBErr()` immediately; the stored code is updated on each call.

## Building from source

### Requirements

- SAS/C compiler 6.58  
- NDK 3.2  
- amigazen project ToolKit or equivalent build tool configuration

### Build commands

```bash
; Using SMakefile
cd Source/
smake
smake install   ; Copies tb.lib and headers into the SDK drawers (see below)
```

`smake install` copies `tb.lib` to `/SDK/lib/` and public headers to `/SDK/Include_h/libraries/` (`tb.h`, `tb_symbols.h`) per the `Source/SMakefile` install rule.

## Using the library in your project

```c
#include <libraries/tb.h>
```

Link against `tb.lib` from your `SMakefile` or project link line. Ensure `TBIMAGES:` is assigned and points to a valid AISS installation before creating images or lists.


## About [amigazen project](http://www.amigazen.com)

*A web, suddenly*

*Forty years meditation*

*Minds awaken, free*

**amigazen project** uses modern software development tools and methods to update and rerelease classic Amiga open source software. Releases include a new AWeb, and a new Amiga Python 2.

Key to the amigazen project approach is ensuring every project can be built with the same common set of development tools and configurations, so the ToolKit project was created to provide a standard configuration for Amiga development. All *amigazen project* releases will be guaranteed to build against the ToolKit standard so that anyone can download and begin contributing straightaway without having to tailor the toolchain for their own setup.

The amigazen project philosophy is based on openness:

*Open* to anyone and everyone	- *Open* source and free for all	- *Open* your mind and create!

PRs for all of amigazen projects are gratefully received at [GitHub](https://github.com/amigazen/). While the focus now is on classic 68k software, it is intended that all amigazen project releases can be ported to other Amiga-like systems including AROS and MorphOS where feasible.

## About ToolKit

**ToolKit** exists to solve the problem that most Amiga software was written in the 1980s and 90s, by individuals working alone, each with their own preferred setup for where their dev tools are run from, where their include files, static libs and other toolchain artifacts could be found, which versions they used and which custom modifications they made. Open source collaboration did not exist then as we know it now.

**ToolKit** from amigazen project is a work in progress to make a standardised installation of not just the Native Developer Kit, but the compilers, build tools and third party components needed to be able to consistently build projects in collaboration with others, without each contributor having to change build files to work with their particular toolchain configuration.

All *amigazen project* releases will release in a ready to build configuration according to the ToolKit standard.

Each component of **ToolKit** is open source and like *tb.lib* here will have its own GitHub repo, while ToolKit itself will be released at https://github.com/amigazen/ToolKit as an easy to install package containing the redistributable components, as well as scripts to easily install the parts that are not freely redistributable from archive.

## Contact

- At GitHub https://github.com/amigazen/toolbox.lib  
- on the web at http://www.amigazen.com/toolkit/ (Amiga browser compatible)  
- or email toolkit@amigazen.com  

## Acknowledgements

*Amiga* is a trademark of **Amiga Inc**.

AISS is the work of Martin "Mason" Merz, available on Aminet
