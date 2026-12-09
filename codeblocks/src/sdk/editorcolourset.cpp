/*
 * This file is part of the Code::Blocks IDE and licensed under the GNU Lesser General Public License, version 3
 * http://www.gnu.org/licenses/lgpl-3.0.html
 *
 * $Revision: 12995 $
 * $Id: editorcolourset.cpp 12995 2022-10-28 07:22:31Z wh11204 $
 * $HeadURL: https://svn.code.sf.net/p/codeblocks/code/branches/release-25.03/src/sdk/editorcolourset.cpp $
 */

#include "sdk_precomp.h"

#ifndef CB_PRECOMP
    #include <wx/dir.h>
    #include <wx/settings.h>

    #include "globals.h"
    #include "cbeditor.h"
    #include "configmanager.h"
    #include "logmanager.h"
    #include "filemanager.h"
    #include "manager.h"
#endif

#include <wx/regex.h>
#include <wx/txtstrm.h>  // wxTextInputStream
#include <wx/wfstream.h> // wxFileInputStream

#include "cbcolourmanager.h"
#include "cbstyledtextctrl.h"

#include "editorcolourset.h"
#include "editorlexerloader.h"
#include "filefilters.h"

#ifdef __WXMSW__
    #include <wx/msw/wrapwin.h>
#endif

namespace
{
struct EditorThemePalette
{
    const char* id;
    bool isDark;
    wxColour bg;
    wxColour fg;
    wxColour gutterBg;
    wxColour gutterFg;
    wxColour foldBg;
    wxColour foldHi;
    wxColour foldMarkerFg;
    wxColour caret;
    wxColour caretLineBg;
    wxColour selBg;
    wxColour comment;
    wxColour docComment;
    wxColour keyword;
    wxColour controlKw;
    wxColour typeClass;
    wxColour funcCol;
    wxColour variable;
    wxColour macroCol;
    wxColour escapeSeq;
    wxColour string;
    wxColour character;
    wxColour number;
    wxColour preproc;
    wxColour operatorCol;
    wxColour braceBg;
    wxColour braceFg;
    wxColour braceBadFg;
    wxColour indentGuide;
    wxColour inactiveFg;
};

static const EditorThemePalette kEditorPalettes[] = {
    { "vscode_dark_modern", true,
      wxColour(0x1f,0x1f,0x1f), wxColour(0xcc,0xcc,0xcc), wxColour(0x1f,0x1f,0x1f), wxColour(0x6e,0x76,0x81),
      wxColour(0x1f,0x1f,0x1f), wxColour(0x1f,0x1f,0x1f), wxColour(0x86,0x86,0x86), wxColour(0xae,0xaf,0xad),
      wxColour(0x28,0x28,0x28), wxColour(0x26,0x4f,0x78), wxColour(0x6a,0x99,0x55), wxColour(0x60,0x8b,0x4e),
      wxColour(0x56,0x9c,0xd6), wxColour(0xc5,0x86,0xc0), wxColour(0x4e,0xc9,0xb0), wxColour(0xdc,0xdc,0xaa),
      wxColour(0x9c,0xdc,0xfe), wxColour(0x4f,0xc1,0xff), wxColour(0xd7,0xba,0x7d), wxColour(0xce,0x91,0x78),
      wxColour(0xce,0x91,0x78), wxColour(0xb5,0xce,0xa8), wxColour(0xc5,0x86,0xc0), wxColour(0xd4,0xd4,0xd4),
      wxColour(0x3a,0x3d,0x41), wxColour(0xff,0xd7,0x00), wxColour(0xf1,0x4c,0x4c), wxColour(0x40,0x40,0x40),
      wxColour(0x86,0x86,0x86) },
    { "vscode_dark_plus", true,
      wxColour(0x1e,0x1e,0x1e), wxColour(0xd4,0xd4,0xd4), wxColour(0x1e,0x1e,0x1e), wxColour(0x85,0x85,0x85),
      wxColour(0x1e,0x1e,0x1e), wxColour(0x1e,0x1e,0x1e), wxColour(0xc5,0xc5,0xc5), wxColour(0xae,0xaf,0xad),
      wxColour(0x28,0x28,0x28), wxColour(0x26,0x4f,0x78), wxColour(0x6a,0x99,0x55), wxColour(0x60,0x8b,0x4e),
      wxColour(0x56,0x9c,0xd6), wxColour(0xc5,0x86,0xc0), wxColour(0x4e,0xc9,0xb0), wxColour(0xdc,0xdc,0xaa),
      wxColour(0x9c,0xdc,0xfe), wxColour(0x4f,0xc1,0xff), wxColour(0xd7,0xba,0x7d), wxColour(0xce,0x91,0x78),
      wxColour(0xce,0x91,0x78), wxColour(0xb5,0xce,0xa8), wxColour(0xc5,0x86,0xc0), wxColour(0xd4,0xd4,0xd4),
      wxColour(0x3a,0x3d,0x41), wxColour(0xff,0xd7,0x00), wxColour(0xf4,0x47,0x47), wxColour(0x40,0x40,0x40),
      wxColour(0x85,0x85,0x85) },
    { "one_dark_pro", true,
      wxColour(0x28,0x2c,0x34), wxColour(0xab,0xb2,0xbf), wxColour(0x28,0x2c,0x34), wxColour(0x4b,0x52,0x63),
      wxColour(0x28,0x2c,0x34), wxColour(0x28,0x2c,0x34), wxColour(0x63,0x6d,0x83), wxColour(0x52,0x8b,0xff),
      wxColour(0x2c,0x31,0x3c), wxColour(0x3e,0x44,0x51), wxColour(0x5c,0x63,0x70), wxColour(0x7f,0x84,0x8e),
      wxColour(0xc6,0x78,0xdd), wxColour(0xc6,0x78,0xdd), wxColour(0xe5,0xc0,0x7b), wxColour(0x61,0xaf,0xef),
      wxColour(0xe0,0x6c,0x75), wxColour(0xd1,0x9a,0x66), wxColour(0x56,0xb6,0xc2), wxColour(0x98,0xc3,0x79),
      wxColour(0x98,0xc3,0x79), wxColour(0xd1,0x9a,0x66), wxColour(0xc6,0x78,0xdd), wxColour(0xab,0xb2,0xbf),
      wxColour(0x3a,0x40,0x4d), wxColour(0xe5,0xc0,0x7b), wxColour(0xe0,0x6c,0x75), wxColour(0x3b,0x40,0x48),
      wxColour(0x5c,0x63,0x70) },
    { "tokyo_night", true,
      wxColour(0x1a,0x1b,0x26), wxColour(0xc0,0xca,0xf5), wxColour(0x1a,0x1b,0x26), wxColour(0x3b,0x42,0x61),
      wxColour(0x1a,0x1b,0x26), wxColour(0x1a,0x1b,0x26), wxColour(0x56,0x5f,0x89), wxColour(0xc0,0xca,0xf5),
      wxColour(0x24,0x28,0x3b), wxColour(0x28,0x34,0x57), wxColour(0x56,0x5f,0x89), wxColour(0x6a,0x76,0xa8),
      wxColour(0x9d,0x7c,0xd8), wxColour(0xbb,0x9a,0xf7), wxColour(0x2a,0xc3,0xde), wxColour(0x7a,0xa2,0xf7),
      wxColour(0xc0,0xca,0xf5), wxColour(0xff,0x9e,0x64), wxColour(0x89,0xdd,0xff), wxColour(0x9e,0xce,0x6a),
      wxColour(0x9e,0xce,0x6a), wxColour(0xff,0x9e,0x64), wxColour(0x7d,0xcf,0xff), wxColour(0x89,0xdd,0xff),
      wxColour(0x29,0x2e,0x42), wxColour(0xff,0x9e,0x64), wxColour(0xf7,0x76,0x8e), wxColour(0x29,0x2e,0x42),
      wxColour(0x56,0x5f,0x89) },
    { "tokyo_night_storm", true,
      wxColour(0x24,0x28,0x3b), wxColour(0xc0,0xca,0xf5), wxColour(0x24,0x28,0x3b), wxColour(0x41,0x48,0x68),
      wxColour(0x24,0x28,0x3b), wxColour(0x24,0x28,0x3b), wxColour(0x56,0x5f,0x89), wxColour(0xc0,0xca,0xf5),
      wxColour(0x29,0x2e,0x42), wxColour(0x36,0x4a,0x82), wxColour(0x56,0x5f,0x89), wxColour(0x6a,0x76,0xa8),
      wxColour(0x9d,0x7c,0xd8), wxColour(0xbb,0x9a,0xf7), wxColour(0x2a,0xc3,0xde), wxColour(0x7a,0xa2,0xf7),
      wxColour(0xc0,0xca,0xf5), wxColour(0xff,0x9e,0x64), wxColour(0x89,0xdd,0xff), wxColour(0x9e,0xce,0x6a),
      wxColour(0x9e,0xce,0x6a), wxColour(0xff,0x9e,0x64), wxColour(0x7d,0xcf,0xff), wxColour(0x89,0xdd,0xff),
      wxColour(0x34,0x3b,0x58), wxColour(0xff,0x9e,0x64), wxColour(0xf7,0x76,0x8e), wxColour(0x3b,0x42,0x61),
      wxColour(0x56,0x5f,0x89) },
    { "catppuccin_mocha", true,
      wxColour(0x1e,0x1e,0x2e), wxColour(0xcd,0xd6,0xf4), wxColour(0x1e,0x1e,0x2e), wxColour(0x58,0x5b,0x70),
      wxColour(0x1e,0x1e,0x2e), wxColour(0x1e,0x1e,0x2e), wxColour(0x7f,0x84,0x9c), wxColour(0xf5,0xe0,0xdc),
      wxColour(0x2a,0x2b,0x3d), wxColour(0x45,0x47,0x5a), wxColour(0x6c,0x70,0x86), wxColour(0x93,0x99,0xb2),
      wxColour(0xcb,0xa6,0xf7), wxColour(0xcb,0xa6,0xf7), wxColour(0xf9,0xe2,0xaf), wxColour(0x89,0xb4,0xfa),
      wxColour(0xcd,0xd6,0xf4), wxColour(0xf5,0xc2,0xe7), wxColour(0xf2,0xcd,0xcd), wxColour(0xa6,0xe3,0xa1),
      wxColour(0x94,0xe2,0xd5), wxColour(0xfa,0xb3,0x87), wxColour(0xf3,0x8b,0xa8), wxColour(0x89,0xdc,0xeb),
      wxColour(0x45,0x47,0x5a), wxColour(0xf9,0xe2,0xaf), wxColour(0xf3,0x8b,0xa8), wxColour(0x31,0x32,0x44),
      wxColour(0x58,0x5b,0x70) },
    { "catppuccin_macchiato", true,
      wxColour(0x24,0x27,0x3a), wxColour(0xca,0xd3,0xf5), wxColour(0x24,0x27,0x3a), wxColour(0x5b,0x60,0x78),
      wxColour(0x24,0x27,0x3a), wxColour(0x24,0x27,0x3a), wxColour(0x80,0x87,0xa2), wxColour(0xf4,0xdb,0xd6),
      wxColour(0x36,0x3a,0x4f), wxColour(0x49,0x4d,0x64), wxColour(0x6e,0x73,0x8d), wxColour(0x93,0x9a,0xb7),
      wxColour(0xc6,0xa0,0xf6), wxColour(0xc6,0xa0,0xf6), wxColour(0xee,0xd4,0x9f), wxColour(0x8a,0xad,0xf4),
      wxColour(0xca,0xd3,0xf5), wxColour(0xf5,0xbd,0xe6), wxColour(0xf0,0xc6,0xc6), wxColour(0xa6,0xda,0x95),
      wxColour(0x8b,0xd5,0xca), wxColour(0xf5,0xa9,0x7f), wxColour(0xed,0x87,0x96), wxColour(0x91,0xd7,0xe3),
      wxColour(0x49,0x4d,0x64), wxColour(0xee,0xd4,0x9f), wxColour(0xed,0x87,0x96), wxColour(0x36,0x3a,0x4f),
      wxColour(0x5b,0x60,0x78) },
    { "dracula", true,
      wxColour(0x28,0x2a,0x36), wxColour(0xf8,0xf8,0xf2), wxColour(0x28,0x2a,0x36), wxColour(0x62,0x72,0xa4),
      wxColour(0x28,0x2a,0x36), wxColour(0x28,0x2a,0x36), wxColour(0x62,0x72,0xa4), wxColour(0xf8,0xf8,0xf2),
      wxColour(0x31,0x34,0x44), wxColour(0x44,0x47,0x5a), wxColour(0x62,0x72,0xa4), wxColour(0x78,0x88,0xb8),
      wxColour(0xff,0x79,0xc6), wxColour(0xff,0x79,0xc6), wxColour(0x8b,0xe9,0xfd), wxColour(0x50,0xfa,0x7b),
      wxColour(0xf8,0xf8,0xf2), wxColour(0xbd,0x93,0xf9), wxColour(0xff,0xb8,0x6c), wxColour(0xf1,0xfa,0x8c),
      wxColour(0xf1,0xfa,0x8c), wxColour(0xbd,0x93,0xf9), wxColour(0xff,0x79,0xc6), wxColour(0xff,0x79,0xc6),
      wxColour(0x44,0x47,0x5a), wxColour(0x50,0xfa,0x7b), wxColour(0xff,0x55,0x55), wxColour(0x3b,0x3e,0x52),
      wxColour(0x62,0x72,0xa4) },
    { "github_dark", true,
      wxColour(0x0d,0x11,0x17), wxColour(0xc9,0xd1,0xd9), wxColour(0x0d,0x11,0x17), wxColour(0x6e,0x76,0x81),
      wxColour(0x0d,0x11,0x17), wxColour(0x0d,0x11,0x17), wxColour(0x8b,0x94,0x9e), wxColour(0x58,0xa6,0xff),
      wxColour(0x16,0x1b,0x22), wxColour(0x26,0x4f,0x78), wxColour(0x8b,0x94,0x9e), wxColour(0x8b,0x94,0x9e),
      wxColour(0xff,0x7b,0x72), wxColour(0xff,0x7b,0x72), wxColour(0xff,0xa6,0x57), wxColour(0xd2,0xa8,0xff),
      wxColour(0x79,0xc0,0xff), wxColour(0x79,0xc0,0xff), wxColour(0x79,0xc0,0xff), wxColour(0xa5,0xd6,0xff),
      wxColour(0xa5,0xd6,0xff), wxColour(0x79,0xc0,0xff), wxColour(0xff,0x7b,0x72), wxColour(0xc9,0xd1,0xd9),
      wxColour(0x30,0x36,0x3d), wxColour(0xff,0xa6,0x57), wxColour(0xf8,0x51,0x49), wxColour(0x21,0x26,0x2d),
      wxColour(0x6e,0x76,0x81) },
    { "github_dark_dimmed", true,
      wxColour(0x22,0x27,0x2e), wxColour(0xad,0xba,0xc7), wxColour(0x22,0x27,0x2e), wxColour(0x63,0x6e,0x7b),
      wxColour(0x22,0x27,0x2e), wxColour(0x22,0x27,0x2e), wxColour(0x76,0x83,0x90), wxColour(0x53,0x9b,0xf5),
      wxColour(0x2d,0x33,0x3b), wxColour(0x2f,0x4f,0x7a), wxColour(0x76,0x83,0x90), wxColour(0x84,0x8d,0x97),
      wxColour(0xf4,0x70,0x67), wxColour(0xf4,0x70,0x67), wxColour(0xf6,0x9d,0x50), wxColour(0xdc,0xa8,0xff),
      wxColour(0x6c,0xb6,0xff), wxColour(0x6c,0xb6,0xff), wxColour(0x6c,0xb6,0xff), wxColour(0x96,0xd0,0xff),
      wxColour(0x96,0xd0,0xff), wxColour(0x6c,0xb6,0xff), wxColour(0xf4,0x70,0x67), wxColour(0xad,0xba,0xc7),
      wxColour(0x37,0x3e,0x47), wxColour(0xf6,0x9d,0x50), wxColour(0xe5,0x53,0x4b), wxColour(0x2d,0x33,0x3b),
      wxColour(0x63,0x6e,0x7b) },
    { "nord", true,
      wxColour(0x2e,0x34,0x40), wxColour(0xd8,0xde,0xe9), wxColour(0x2e,0x34,0x40), wxColour(0x61,0x6e,0x88),
      wxColour(0x2e,0x34,0x40), wxColour(0x2e,0x34,0x40), wxColour(0x7b,0x88,0xa1), wxColour(0xd8,0xde,0xe9),
      wxColour(0x3b,0x42,0x52), wxColour(0x43,0x4c,0x5e), wxColour(0x61,0x6e,0x88), wxColour(0x7b,0x88,0xa1),
      wxColour(0x81,0xa1,0xc1), wxColour(0x81,0xa1,0xc1), wxColour(0x8f,0xbc,0xbb), wxColour(0x88,0xc0,0xd0),
      wxColour(0xd8,0xde,0xe9), wxColour(0xd0,0x87,0x70), wxColour(0xeb,0xcb,0x8b), wxColour(0xa3,0xbe,0x8c),
      wxColour(0xa3,0xbe,0x8c), wxColour(0xb4,0x8e,0xad), wxColour(0x5e,0x81,0xac), wxColour(0x81,0xa1,0xc1),
      wxColour(0x4c,0x56,0x6a), wxColour(0xeb,0xcb,0x8b), wxColour(0xbf,0x61,0x6a), wxColour(0x43,0x4c,0x5e),
      wxColour(0x61,0x6e,0x88) },
    { "gruvbox_dark", true,
      wxColour(0x28,0x28,0x28), wxColour(0xeb,0xdb,0xb2), wxColour(0x28,0x28,0x28), wxColour(0x7c,0x6f,0x64),
      wxColour(0x28,0x28,0x28), wxColour(0x28,0x28,0x28), wxColour(0x92,0x83,0x74), wxColour(0xeb,0xdb,0xb2),
      wxColour(0x32,0x30,0x2f), wxColour(0x50,0x49,0x45), wxColour(0x92,0x83,0x74), wxColour(0xa8,0x99,0x84),
      wxColour(0xfb,0x49,0x34), wxColour(0xfb,0x49,0x34), wxColour(0xfa,0xbd,0x2f), wxColour(0xb8,0xbb,0x26),
      wxColour(0x83,0xa5,0x98), wxColour(0xfe,0x80,0x19), wxColour(0xfe,0x80,0x19), wxColour(0xb8,0xbb,0x26),
      wxColour(0xb8,0xbb,0x26), wxColour(0xd3,0x86,0x9b), wxColour(0x8e,0xc0,0x7c), wxColour(0xeb,0xdb,0xb2),
      wxColour(0x50,0x49,0x45), wxColour(0xfa,0xbd,0x2f), wxColour(0xfb,0x49,0x34), wxColour(0x3c,0x38,0x36),
      wxColour(0x7c,0x6f,0x64) },
    { "monokai_pro", true,
      wxColour(0x2d,0x2a,0x2e), wxColour(0xfc,0xfc,0xfa), wxColour(0x2d,0x2a,0x2e), wxColour(0x72,0x70,0x72),
      wxColour(0x2d,0x2a,0x2e), wxColour(0x2d,0x2a,0x2e), wxColour(0x93,0x92,0x93), wxColour(0xfc,0xfc,0xfa),
      wxColour(0x38,0x35,0x39), wxColour(0x5b,0x59,0x5c), wxColour(0x72,0x70,0x72), wxColour(0x93,0x92,0x93),
      wxColour(0x78,0xdc,0xe8), wxColour(0xff,0x61,0x88), wxColour(0x78,0xdc,0xe8), wxColour(0xa9,0xdc,0x76),
      wxColour(0xfc,0xfc,0xfa), wxColour(0xab,0x9d,0xf2), wxColour(0xab,0x9d,0xf2), wxColour(0xff,0xd8,0x66),
      wxColour(0xff,0xd8,0x66), wxColour(0xab,0x9d,0xf2), wxColour(0xff,0x61,0x88), wxColour(0x93,0x92,0x93),
      wxColour(0x5b,0x59,0x5c), wxColour(0xff,0xd8,0x66), wxColour(0xff,0x61,0x88), wxColour(0x40,0x3e,0x41),
      wxColour(0x72,0x70,0x72) },
    { "rose_pine", true,
      wxColour(0x1f,0x1d,0x2e), wxColour(0xe0,0xde,0xf4), wxColour(0x1f,0x1d,0x2e), wxColour(0x6e,0x6a,0x86),
      wxColour(0x1f,0x1d,0x2e), wxColour(0x1f,0x1d,0x2e), wxColour(0x90,0x8c,0xaa), wxColour(0xeb,0xbc,0xba),
      wxColour(0x26,0x23,0x3a), wxColour(0x40,0x3d,0x52), wxColour(0x6e,0x6a,0x86), wxColour(0x90,0x8c,0xaa),
      wxColour(0x31,0x74,0x8f), wxColour(0xeb,0x6f,0x92), wxColour(0x9c,0xcf,0xd8), wxColour(0xeb,0xbc,0xba),
      wxColour(0xe0,0xde,0xf4), wxColour(0xc4,0xa7,0xe7), wxColour(0xf6,0xc1,0x77), wxColour(0xf6,0xc1,0x77),
      wxColour(0xf6,0xc1,0x77), wxColour(0xeb,0xbc,0xba), wxColour(0x31,0x74,0x8f), wxColour(0x90,0x8c,0xaa),
      wxColour(0x40,0x3d,0x52), wxColour(0xf6,0xc1,0x77), wxColour(0xeb,0x6f,0x92), wxColour(0x2a,0x27,0x3f),
      wxColour(0x6e,0x6a,0x86) },
    { "ayu_dark", true,
      wxColour(0x0f,0x14,0x19), wxColour(0xbf,0xbd,0xb6), wxColour(0x0f,0x14,0x19), wxColour(0x56,0x5b,0x66),
      wxColour(0x0f,0x14,0x19), wxColour(0x0f,0x14,0x19), wxColour(0x6c,0x73,0x80), wxColour(0xe6,0xb4,0x50),
      wxColour(0x13,0x17,0x21), wxColour(0x25,0x33,0x40), wxColour(0x5c,0x67,0x73), wxColour(0x6c,0x73,0x80),
      wxColour(0xff,0x8f,0x40), wxColour(0xff,0x8f,0x40), wxColour(0x59,0xc2,0xff), wxColour(0xff,0xb4,0x54),
      wxColour(0xbf,0xbd,0xb6), wxColour(0xf2,0x96,0x68), wxColour(0x95,0xe6,0xcb), wxColour(0xaa,0xd9,0x4c),
      wxColour(0x95,0xe6,0xcb), wxColour(0xd2,0xa6,0xff), wxColour(0xf0,0x71,0x78), wxColour(0xf2,0x96,0x68),
      wxColour(0x25,0x33,0x40), wxColour(0xff,0xb4,0x54), wxColour(0xd9,0x57,0x57), wxColour(0x1c,0x21,0x2b),
      wxColour(0x56,0x5b,0x66) },
    { "palenight", true,
      wxColour(0x29,0x2d,0x3e), wxColour(0xa6,0xac,0xcd), wxColour(0x29,0x2d,0x3e), wxColour(0x67,0x6e,0x95),
      wxColour(0x29,0x2d,0x3e), wxColour(0x29,0x2d,0x3e), wxColour(0x7f,0x85,0xa3), wxColour(0xff,0xcc,0x00),
      wxColour(0x32,0x37,0x4d), wxColour(0x44,0x42,0x67), wxColour(0x67,0x6e,0x95), wxColour(0x7f,0x85,0xa3),
      wxColour(0xc7,0x92,0xea), wxColour(0xc7,0x92,0xea), wxColour(0xff,0xcb,0x6b), wxColour(0x82,0xaa,0xff),
      wxColour(0xf0,0x71,0x78), wxColour(0xf7,0x8c,0x6c), wxColour(0x89,0xdd,0xff), wxColour(0xc3,0xe8,0x8d),
      wxColour(0x89,0xdd,0xff), wxColour(0xf7,0x8c,0x6c), wxColour(0xc7,0x92,0xea), wxColour(0x89,0xdd,0xff),
      wxColour(0x44,0x42,0x67), wxColour(0xff,0xcb,0x6b), wxColour(0xff,0x53,0x70), wxColour(0x3a,0x40,0x58),
      wxColour(0x67,0x6e,0x95) },
    { "solarized_dark", true,
      wxColour(0x00,0x2b,0x36), wxColour(0x83,0x94,0x96), wxColour(0x00,0x2b,0x36), wxColour(0x58,0x6e,0x75),
      wxColour(0x00,0x2b,0x36), wxColour(0x00,0x2b,0x36), wxColour(0x65,0x7b,0x83), wxColour(0x93,0xa1,0xa1),
      wxColour(0x07,0x36,0x42), wxColour(0x07,0x36,0x42), wxColour(0x58,0x6e,0x75), wxColour(0x65,0x7b,0x83),
      wxColour(0x85,0x99,0x00), wxColour(0x85,0x99,0x00), wxColour(0xb5,0x89,0x00), wxColour(0x26,0x8b,0xd2),
      wxColour(0x93,0xa1,0xa1), wxColour(0xcb,0x4b,0x16), wxColour(0xdc,0x32,0x2f), wxColour(0x2a,0xa1,0x98),
      wxColour(0x2a,0xa1,0x98), wxColour(0xd3,0x36,0x82), wxColour(0xcb,0x4b,0x16), wxColour(0x93,0xa1,0xa1),
      wxColour(0x07,0x36,0x42), wxColour(0xcb,0x4b,0x16), wxColour(0xdc,0x32,0x2f), wxColour(0x07,0x36,0x42),
      wxColour(0x58,0x6e,0x75) },
    { "everforest_dark", true,
      wxColour(0x2d,0x35,0x3b), wxColour(0xd3,0xc6,0xaa), wxColour(0x2d,0x35,0x3b), wxColour(0x7a,0x84,0x78),
      wxColour(0x2d,0x35,0x3b), wxColour(0x2d,0x35,0x3b), wxColour(0x85,0x92,0x89), wxColour(0xd3,0xc6,0xaa),
      wxColour(0x34,0x3f,0x44), wxColour(0x54,0x3a,0x48), wxColour(0x85,0x92,0x89), wxColour(0x9d,0xa9,0xa0),
      wxColour(0xe6,0x7e,0x80), wxColour(0xe6,0x7e,0x80), wxColour(0xdb,0xbc,0x7f), wxColour(0xa7,0xc0,0x80),
      wxColour(0xd3,0xc6,0xaa), wxColour(0xe6,0x98,0x75), wxColour(0x83,0xc0,0x92), wxColour(0xa7,0xc0,0x80),
      wxColour(0x83,0xc0,0x92), wxColour(0xd6,0x99,0xb6), wxColour(0xe6,0x98,0x75), wxColour(0xd3,0xc6,0xaa),
      wxColour(0x47,0x52,0x58), wxColour(0xdb,0xbc,0x7f), wxColour(0xe6,0x7e,0x80), wxColour(0x3d,0x48,0x4d),
      wxColour(0x7a,0x84,0x78) },
    // ── Light Palettes (11; classic_light uses stock colours) ─────────────────
    { "vscode_light_modern", false,
      wxColour(0xff,0xff,0xff), wxColour(0x1f,0x1f,0x1f), wxColour(0xf8,0xf8,0xf8), wxColour(0x6e,0x76,0x81),
      wxColour(0xf8,0xf8,0xf8), wxColour(0xf8,0xf8,0xf8), wxColour(0x6e,0x76,0x81), wxColour(0x00,0x00,0x00),
      wxColour(0xf3,0xf6,0xfa), wxColour(0xad,0xd6,0xff), wxColour(0x00,0x80,0x00), wxColour(0x00,0x80,0x00),
      wxColour(0x00,0x00,0xff), wxColour(0xaf,0x00,0xdb), wxColour(0x26,0x7f,0x99), wxColour(0x79,0x5e,0x26),
      wxColour(0x00,0x10,0x80), wxColour(0x00,0x70,0xc1), wxColour(0xee,0x00,0x00), wxColour(0xa3,0x15,0x15),
      wxColour(0xa3,0x15,0x15), wxColour(0x09,0x86,0x58), wxColour(0xaf,0x00,0xdb), wxColour(0x3b,0x3b,0x3b),
      wxColour(0xe5,0xeb,0xf1), wxColour(0x04,0x31,0xfa), wxColour(0xcd,0x31,0x31), wxColour(0xe5,0xe5,0xe5),
      wxColour(0x8c,0x95,0x9f) },
    { "vscode_light_plus", false,
      wxColour(0xff,0xff,0xff), wxColour(0x00,0x00,0x00), wxColour(0xff,0xff,0xff), wxColour(0x23,0x78,0x93),
      wxColour(0xff,0xff,0xff), wxColour(0xff,0xff,0xff), wxColour(0x6e,0x6e,0x6e), wxColour(0x00,0x00,0x00),
      wxColour(0xf3,0xf3,0xf3), wxColour(0xad,0xd6,0xff), wxColour(0x00,0x80,0x00), wxColour(0x00,0x80,0x00),
      wxColour(0x00,0x00,0xff), wxColour(0xaf,0x00,0xdb), wxColour(0x26,0x7f,0x99), wxColour(0x79,0x5e,0x26),
      wxColour(0x00,0x10,0x80), wxColour(0x00,0x70,0xc1), wxColour(0xee,0x00,0x00), wxColour(0xa3,0x15,0x15),
      wxColour(0xa3,0x15,0x15), wxColour(0x09,0x86,0x58), wxColour(0xaf,0x00,0xdb), wxColour(0x00,0x00,0x00),
      wxColour(0xe4,0xe6,0xf1), wxColour(0x04,0x31,0xfa), wxColour(0xcd,0x31,0x31), wxColour(0xe5,0xe5,0xe5),
      wxColour(0x80,0x80,0x80) },
    { "github_light", false,
      wxColour(0xff,0xff,0xff), wxColour(0x24,0x29,0x2f), wxColour(0xff,0xff,0xff), wxColour(0x8c,0x95,0x9f),
      wxColour(0xff,0xff,0xff), wxColour(0xff,0xff,0xff), wxColour(0x57,0x60,0x6a), wxColour(0x09,0x69,0xda),
      wxColour(0xf6,0xf8,0xfa), wxColour(0xb6,0xe3,0xff), wxColour(0x6e,0x77,0x81), wxColour(0x57,0x60,0x6a),
      wxColour(0xcf,0x22,0x2e), wxColour(0xcf,0x22,0x2e), wxColour(0x95,0x38,0x00), wxColour(0x82,0x50,0xdf),
      wxColour(0x05,0x50,0xae), wxColour(0x05,0x50,0xae), wxColour(0x0a,0x30,0x69), wxColour(0x0a,0x30,0x69),
      wxColour(0x0a,0x30,0x69), wxColour(0x05,0x50,0xae), wxColour(0xcf,0x22,0x2e), wxColour(0x24,0x29,0x2f),
      wxColour(0xd8,0xde,0xe4), wxColour(0x09,0x69,0xda), wxColour(0xcf,0x22,0x2e), wxColour(0xea,0xee,0xf2),
      wxColour(0x8c,0x95,0x9f) },
    { "one_light", false,
      wxColour(0xfa,0xfa,0xfa), wxColour(0x38,0x3a,0x42), wxColour(0xfa,0xfa,0xfa), wxColour(0x9d,0x9d,0x9f),
      wxColour(0xfa,0xfa,0xfa), wxColour(0xfa,0xfa,0xfa), wxColour(0x69,0x6c,0x77), wxColour(0x52,0x6f,0xff),
      wxColour(0xf0,0xf0,0xf1), wxColour(0xd5,0xe0,0xf5), wxColour(0xa0,0xa1,0xa7), wxColour(0x69,0x6c,0x77),
      wxColour(0xa6,0x26,0xa4), wxColour(0xa6,0x26,0xa4), wxColour(0xc1,0x84,0x01), wxColour(0x40,0x78,0xf2),
      wxColour(0xe4,0x56,0x49), wxColour(0x98,0x68,0x01), wxColour(0x01,0x84,0xbc), wxColour(0x50,0xa1,0x4f),
      wxColour(0x50,0xa1,0x4f), wxColour(0x98,0x68,0x01), wxColour(0xa6,0x26,0xa4), wxColour(0x38,0x3a,0x42),
      wxColour(0xe5,0xe5,0xe6), wxColour(0x40,0x78,0xf2), wxColour(0xe4,0x56,0x49), wxColour(0xe5,0xe5,0xe6),
      wxColour(0xa0,0xa1,0xa7) },
    { "catppuccin_latte", false,
      wxColour(0xef,0xf1,0xf5), wxColour(0x4c,0x4f,0x69), wxColour(0xe6,0xe9,0xef), wxColour(0x8c,0x8f,0xa1),
      wxColour(0xe6,0xe9,0xef), wxColour(0xe6,0xe9,0xef), wxColour(0x6c,0x6f,0x85), wxColour(0xdc,0x8a,0x78),
      wxColour(0xe6,0xe9,0xef), wxColour(0xcc,0xd0,0xda), wxColour(0x8c,0x8f,0xa1), wxColour(0x7c,0x7f,0x93),
      wxColour(0x88,0x39,0xef), wxColour(0x88,0x39,0xef), wxColour(0xdf,0x8e,0x1d), wxColour(0x1e,0x66,0xf5),
      wxColour(0x4c,0x4f,0x69), wxColour(0xea,0x76,0xcb), wxColour(0xdd,0x78,0x78), wxColour(0x40,0xa0,0x2b),
      wxColour(0x17,0x92,0x99), wxColour(0xfe,0x64,0x0b), wxColour(0xd2,0x0f,0x39), wxColour(0x04,0xa5,0xe5),
      wxColour(0xcc,0xd0,0xda), wxColour(0xdf,0x8e,0x1d), wxColour(0xd2,0x0f,0x39), wxColour(0xdc,0xe0,0xe8),
      wxColour(0x9c,0xa0,0xb0) },
    { "tokyo_night_day", false,
      wxColour(0xe1,0xe2,0xe7), wxColour(0x37,0x60,0xbf), wxColour(0xd5,0xd6,0xdb), wxColour(0x84,0x8c,0xb5),
      wxColour(0xd5,0xd6,0xdb), wxColour(0xd5,0xd6,0xdb), wxColour(0x61,0x72,0xb0), wxColour(0x2e,0x7d,0xe9),
      wxColour(0xd5,0xd6,0xdb), wxColour(0xb7,0xc1,0xe3), wxColour(0x84,0x8c,0xb5), wxColour(0x61,0x72,0xb0),
      wxColour(0x98,0x54,0xf1), wxColour(0x78,0x47,0xbd), wxColour(0x00,0x71,0x97), wxColour(0x2e,0x7d,0xe9),
      wxColour(0x37,0x60,0xbf), wxColour(0xb1,0x5c,0x00), wxColour(0x00,0x6a,0x83), wxColour(0x58,0x75,0x39),
      wxColour(0x58,0x75,0x39), wxColour(0xb1,0x5c,0x00), wxColour(0xf5,0x2a,0x65), wxColour(0x00,0x6a,0x83),
      wxColour(0xc4,0xc5,0xcb), wxColour(0xb1,0x5c,0x00), wxColour(0xf5,0x2a,0x65), wxColour(0xc4,0xc8,0xda),
      wxColour(0x84,0x8c,0xb5) },
    { "solarized_light", false,
      wxColour(0xfd,0xf6,0xe3), wxColour(0x58,0x6e,0x75), wxColour(0xee,0xe8,0xd5), wxColour(0x93,0xa1,0xa1),
      wxColour(0xee,0xe8,0xd5), wxColour(0xee,0xe8,0xd5), wxColour(0x65,0x7b,0x83), wxColour(0x07,0x36,0x42),
      wxColour(0xee,0xe8,0xd5), wxColour(0xd3,0xcb,0xb7), wxColour(0x93,0xa1,0xa1), wxColour(0x83,0x94,0x96),
      wxColour(0x85,0x99,0x00), wxColour(0x85,0x99,0x00), wxColour(0xb5,0x89,0x00), wxColour(0x26,0x8b,0xd2),
      wxColour(0x58,0x6e,0x75), wxColour(0xcb,0x4b,0x16), wxColour(0xdc,0x32,0x2f), wxColour(0x2a,0xa1,0x98),
      wxColour(0x2a,0xa1,0x98), wxColour(0xd3,0x36,0x82), wxColour(0xcb,0x4b,0x16), wxColour(0x58,0x6e,0x75),
      wxColour(0xdf,0xd8,0xc0), wxColour(0xcb,0x4b,0x16), wxColour(0xdc,0x32,0x2f), wxColour(0xdd,0xd6,0xc1),
      wxColour(0x93,0xa1,0xa1) },
    { "gruvbox_light", false,
      wxColour(0xfb,0xf1,0xc7), wxColour(0x3c,0x38,0x36), wxColour(0xf2,0xe5,0xbc), wxColour(0x92,0x83,0x74),
      wxColour(0xf2,0xe5,0xbc), wxColour(0xf2,0xe5,0xbc), wxColour(0x7c,0x6f,0x64), wxColour(0x28,0x28,0x28),
      wxColour(0xf2,0xe5,0xbc), wxColour(0xd5,0xc4,0xa1), wxColour(0x92,0x83,0x74), wxColour(0x7c,0x6f,0x64),
      wxColour(0x9d,0x00,0x06), wxColour(0x9d,0x00,0x06), wxColour(0xb5,0x76,0x14), wxColour(0x79,0x74,0x0e),
      wxColour(0x07,0x66,0x78), wxColour(0xaf,0x3a,0x03), wxColour(0xaf,0x3a,0x03), wxColour(0x79,0x74,0x0e),
      wxColour(0x79,0x74,0x0e), wxColour(0x8f,0x3f,0x71), wxColour(0x42,0x7b,0x58), wxColour(0x3c,0x38,0x36),
      wxColour(0xd5,0xc4,0xa1), wxColour(0xb5,0x76,0x14), wxColour(0x9d,0x00,0x06), wxColour(0xeb,0xdb,0xb2),
      wxColour(0x92,0x83,0x74) },
    { "rose_pine_dawn", false,
      wxColour(0xfa,0xf4,0xed), wxColour(0x57,0x52,0x79), wxColour(0xf2,0xe9,0xe1), wxColour(0x98,0x93,0xa5),
      wxColour(0xf2,0xe9,0xe1), wxColour(0xf2,0xe9,0xe1), wxColour(0x79,0x75,0x93), wxColour(0x57,0x52,0x79),
      wxColour(0xf2,0xe9,0xe1), wxColour(0xdf,0xda,0xd9), wxColour(0x98,0x93,0xa5), wxColour(0x79,0x75,0x93),
      wxColour(0x28,0x69,0x83), wxColour(0xb4,0x63,0x7a), wxColour(0x56,0x94,0x9f), wxColour(0xd7,0x82,0x7e),
      wxColour(0x57,0x52,0x79), wxColour(0x90,0x7a,0xa9), wxColour(0xea,0x9d,0x34), wxColour(0xea,0x9d,0x34),
      wxColour(0xea,0x9d,0x34), wxColour(0xd7,0x82,0x7e), wxColour(0x28,0x69,0x83), wxColour(0x57,0x52,0x79),
      wxColour(0xdf,0xda,0xd9), wxColour(0xea,0x9d,0x34), wxColour(0xb4,0x63,0x7a), wxColour(0xec,0xe4,0xdc),
      wxColour(0x98,0x93,0xa5) },
    { "ayu_light", false,
      wxColour(0xfa,0xfa,0xfa), wxColour(0x5c,0x61,0x66), wxColour(0xf3,0xf4,0xf5), wxColour(0x9c,0xa3,0xab),
      wxColour(0xf3,0xf4,0xf5), wxColour(0xf3,0xf4,0xf5), wxColour(0x8a,0x91,0x99), wxColour(0xff,0x99,0x40),
      wxColour(0xf0,0xf2,0xf4), wxColour(0xd3,0xe1,0xf1), wxColour(0xab,0xb0,0xb6), wxColour(0x8a,0x91,0x99),
      wxColour(0xfa,0x8d,0x3e), wxColour(0xfa,0x8d,0x3e), wxColour(0x39,0x9e,0xe6), wxColour(0xf2,0xae,0x49),
      wxColour(0x5c,0x61,0x66), wxColour(0xed,0x93,0x66), wxColour(0x4c,0xbf,0x99), wxColour(0x86,0xb3,0x00),
      wxColour(0x4c,0xbf,0x99), wxColour(0xa3,0x7a,0xcc), wxColour(0xf0,0x71,0x71), wxColour(0x5c,0x61,0x66),
      wxColour(0xe3,0xe6,0xe9), wxColour(0xf2,0xae,0x49), wxColour(0xe6,0x50,0x50), wxColour(0xe6,0xe9,0xec),
      wxColour(0x9c,0xa3,0xab) },
    { "nord_light", false,
      wxColour(0xec,0xef,0xf4), wxColour(0x2e,0x34,0x40), wxColour(0xe5,0xe9,0xf0), wxColour(0x7b,0x88,0xa1),
      wxColour(0xe5,0xe9,0xf0), wxColour(0xe5,0xe9,0xf0), wxColour(0x4c,0x56,0x6a), wxColour(0x5e,0x81,0xac),
      wxColour(0xe5,0xe9,0xf0), wxColour(0xc8,0xd3,0xe3), wxColour(0x7b,0x88,0xa1), wxColour(0x4c,0x56,0x6a),
      wxColour(0x5e,0x81,0xac), wxColour(0x5e,0x81,0xac), wxColour(0x3a,0x7d,0x7b), wxColour(0x4c,0x7a,0x9c),
      wxColour(0x2e,0x34,0x40), wxColour(0xbf,0x61,0x6a), wxColour(0x8f,0x6d,0x27), wxColour(0x4f,0x7d,0x3c),
      wxColour(0x3a,0x7d,0x7b), wxColour(0x8a,0x54,0x80), wxColour(0x5e,0x81,0xac), wxColour(0x2e,0x34,0x40),
      wxColour(0xd8,0xde,0xe9), wxColour(0xb4,0x8e,0xad), wxColour(0xbf,0x61,0x6a), wxColour(0xd8,0xde,0xe9),
      wxColour(0x7b,0x88,0xa1) }
};

static const EditorThemePalette* FindEditorPalette(const wxString& id)
{
    for (const auto& p : kEditorPalettes)
    {
        if (id == p.id)
            return &p;
    }
    return nullptr;
}

static const EditorThemePalette* ResolvePaletteForColourSet(const wxString& setName)
{
    const EditorThemePalette* pal = FindEditorPalette(setName);
    if (!pal && (setName.IsEmpty() || setName == COLORSET_DEFAULT))
    {
        const wxString appThemeId = Manager::Get()->GetConfigManager(_T("app"))->Read(_T("/app_theme/id"), _T("one_dark_pro"));
        if (appThemeId != _T("classic_light"))
            pal = FindEditorPalette(appThemeId);
    }
    return pal;
}

#ifdef __WXMSW__
static void ApplyScintillaScrollTheme(cbStyledTextCtrl* control, bool dark)
{
    if (!control || !control->GetHWND())
        return;
    typedef HRESULT (WINAPI *SetWindowThemeFn)(HWND, LPCWSTR, LPCWSTR);
    static SetWindowThemeFn pSetWindowTheme = nullptr;
    static bool s_Resolved = false;
    if (!s_Resolved)
    {
        s_Resolved = true;
        HMODULE hUx = ::GetModuleHandleW(L"uxtheme.dll");
        if (!hUx) hUx = ::LoadLibraryW(L"uxtheme.dll");
        if (hUx)
            pSetWindowTheme = reinterpret_cast<SetWindowThemeFn>(::GetProcAddress(hUx, "SetWindowTheme"));
    }
    if (pSetWindowTheme)
        pSetWindowTheme(reinterpret_cast<HWND>(control->GetHWND()), dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
}
#endif
} // namespace

static bool IsCoreLexerFile(const wxString& filename)
{
    if (wxGetEnv(wxT("CB_ALL_LEXERS"), nullptr))
        return true;
    static const wxChar* const coreNames[] = {
        wxT("lexer_cpp.xml"),
        wxT("lexer_plain.xml")
    };
    for (size_t i = 0; i < sizeof(coreNames) / sizeof(coreNames[0]); ++i)
    {
        if (filename.CmpNoCase(coreNames[i]) == 0)
            return true;
    }
    return false;
}

bool EditorColourSet::IsBuiltInAppTheme(const wxString& setName)
{
    return FindEditorPalette(setName) != nullptr;
}

wxString EditorColourSet::GetColourSetNameForAppTheme(const wxString& appThemeId)
{
    return FindEditorPalette(appThemeId) ? appThemeId : wxString(COLORSET_DEFAULT);
}

bool EditorColourSet::GetAppThemeEditorDefaults(const wxString& appThemeId, AppThemeEditorDefaults& out)
{
    const EditorThemePalette* pal = FindEditorPalette(appThemeId);
    if (!pal)
        return false;
    out.bg           = pal->bg;
    out.fg           = pal->fg;
    out.gutterBg     = pal->gutterBg;
    out.gutterFg     = pal->gutterFg;
    out.foldBg       = pal->foldBg;
    out.foldHi       = pal->foldHi;
    out.foldMarkerFg = pal->foldMarkerFg;
    out.caret        = pal->caret;
    out.caretLineBg  = pal->caretLineBg;
    out.selBg        = pal->selBg;
    return true;
}

EditorColourSet::EditorColourSet(const wxString& setName)
    : m_Name(setName),
      m_allLexersLoaded(false)
{
    if (m_Name.IsEmpty())
        m_Name = COLORSET_DEFAULT;

    LoadAvailableSets(true);
    Load();
}

EditorColourSet::EditorColourSet(const EditorColourSet& other) :// copy ctor
    m_Name(other.m_Name),
    m_PlainTextLexerID(other.m_PlainTextLexerID),
    m_allLexersLoaded(other.m_allLexersLoaded)
{
    m_Sets.clear();

    for (OptionSetsMap::const_iterator it = other.m_Sets.begin(); it != other.m_Sets.end(); ++it)
    {
        OptionSet& mset = m_Sets[it->first];

        mset.m_Langs = it->second.m_Langs;
        mset.m_Lexers = it->second.m_Lexers;
        for (int i = 0; i <= wxSCI_KEYWORDSET_MAX; ++i)
        {
            mset.m_Keywords[i] = it->second.m_Keywords[i];
            mset.m_originalKeywords[i] = it->second.m_originalKeywords[i];
        }
        mset.m_FileMasks = it->second.m_FileMasks;
        mset.m_originalFileMasks = it->second.m_originalFileMasks;
        mset.m_SampleCode = it->second.m_SampleCode;
        mset.m_BreakLine = it->second.m_BreakLine;
        mset.m_DebugLine = it->second.m_DebugLine;
        mset.m_ErrorLine = it->second.m_ErrorLine;
        mset.comment = it->second.comment;
        mset.m_CaseSensitive = it->second.m_CaseSensitive;
        const OptionColours& value = it->second.m_Colours;
        for (unsigned int i = 0; i < value.GetCount(); ++i)
        {
            AddOption(it->first, value[i]);
        }
    }
}

EditorColourSet::~EditorColourSet()
{
    ClearAllOptionColours();
}

void EditorColourSet::ClearAllOptionColours()
{
   for (OptionSetsMap::iterator map_it = m_Sets.begin();
                                                   map_it != m_Sets.end(); ++map_it)
    {
        for (OptionColours::iterator vec_it = (*map_it).second.m_Colours.begin();
                            vec_it != (*map_it).second.m_Colours.end(); ++vec_it)
        {
            delete (*vec_it);
        }
    }
    m_Sets.clear();
}

void EditorColourSet::LoadAvailableSets(bool coreOnly)
{
    // no need for syntax highlighting if batch building
    if (Manager::IsBatchBuild())
        return;

    std::set<HighlightLanguage> existingLangs;
    for (OptionSetsMap::const_iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
        existingLangs.insert(it->first);

    wxDir dir;
    wxString filename;
    FileManager *fm = FileManager::Get();
    std::list<LoaderBase*> loaders;
    int count = 0;

    // user paths first
    wxString path = ConfigManager::GetFolder(sdDataUser) + _T("/lexers/");
    if (wxDirExists(path) && dir.Open(path))
    {
        Manager::Get()->GetLogManager()->Log(wxString::Format(_("Scanning for lexers in %s..."), path));
        bool ok = dir.GetFirst(&filename, _T("lexer_*.xml"), wxDIR_FILES);
        while (ok)
        {
            if (coreOnly ? IsCoreLexerFile(filename) : !IsCoreLexerFile(filename))
            {
                loaders.push_back(fm->Load(path + filename));
                ++count;
            }
            ok = dir.GetNext(&filename);
        }
        Manager::Get()->GetLogManager()->Log(wxString::Format(_("Found %d lexers"), count));
        count = 0;
    }

    // global paths next
    path = ConfigManager::GetFolder(sdDataGlobal) + _T("/lexers/");
    if (wxDirExists(path) && dir.Open(path))
    {
        Manager::Get()->GetLogManager()->Log(wxString::Format(_("Scanning for lexers in %s..."), path));
        bool ok = dir.GetFirst(&filename, _T("lexer_*.xml"), wxDIR_FILES);
        while (ok)
        {
            if (coreOnly ? IsCoreLexerFile(filename) : !IsCoreLexerFile(filename))
            {
                loaders.push_back(fm->Load(path + filename));
                ++count;
            }
            ok = dir.GetNext(&filename);
        }
        Manager::Get()->GetLogManager()->Log(wxString::Format(_("Found %d lexers"), count));
    }

    if (!coreOnly)
        m_allLexersLoaded = true;
    else if (wxGetEnv(wxT("CB_ALL_LEXERS"), nullptr))
        m_allLexersLoaded = true;

    EditorLexerLoader lex(this);
    for (std::list<LoaderBase*>::iterator it = loaders.begin(); it != loaders.end(); ++it)
        lex.Load(*it);

    ::Delete(loaders);


    for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
    {
        wxString lang = it->second.m_Langs;
        if (lang.IsEmpty())
            continue;

        // keep the original filemasks and keywords, so we know what needs saving later
        for (int i = 0; i <= wxSCI_KEYWORDSET_MAX; ++i)
        {
            it->second.m_originalKeywords[i] = it->second.m_Keywords[i];
        }
        it->second.m_originalFileMasks = it->second.m_FileMasks;

        // remove old settings, no longer used
        unsigned int i = 0;
        while (i < it->second.m_Colours.GetCount())
        {
            OptionColour* opt = it->second.m_Colours.Item(i);
            // valid values are:
            if (opt->value < 0 &&               // styles >= 0
                opt->value != cbSELECTION &&    // cbSELECTION
                opt->value != cbHIGHLIGHT_LINE) // cbHIGHLIGHT_LINE
            {
                it->second.m_Colours.Remove(opt);
                delete opt;
            }
            else
                ++i;
        }
    }

    ApplyAppThemeDefaults(existingLangs);
}

void EditorColourSet::ApplyAppThemeDefaults(const std::set<HighlightLanguage>& skipLangs)
{
    const EditorThemePalette* pal = ResolvePaletteForColourSet(m_Name);
    if (!pal)
        return;

    auto setOpt = [](OptionColour* opt, const wxColour& fore, const wxColour& back,
                     bool bold, bool italics, bool underlined)
    {
        opt->fore = opt->originalfore = fore;
        opt->back = opt->originalback = back;
        opt->bold = opt->originalbold = bold;
        opt->italics = opt->originalitalics = italics;
        opt->underlined = opt->originalunderlined = underlined;
        opt->originalisStyle = opt->isStyle;
    };

    for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
    {
        if (it->first == HL_NONE || it->first == HL_AUTO || it->second.m_Langs.IsEmpty() || skipLangs.count(it->first))
            continue;

        if (OptionColour* opt = GetOptionByValue(it->first, cbSELECTION))
            setOpt(opt, wxNullColour, pal->selBg, false, false, false);
        if (OptionColour* opt = GetOptionByValue(it->first, cbHIGHLIGHT_LINE))
            setOpt(opt, wxNullColour, pal->caretLineBg, false, false, false);
        if (OptionColour* opt = GetOptionByValue(it->first, wxSCI_STYLE_BRACELIGHT))
            setOpt(opt, pal->braceFg, pal->braceBg, true, false, false);
        if (OptionColour* opt = GetOptionByValue(it->first, wxSCI_STYLE_BRACEBAD))
            setOpt(opt, pal->braceBadFg, wxNullColour, true, false, false);
        if (OptionColour* opt = GetOptionByValue(it->first, wxSCI_STYLE_INDENTGUIDE))
            setOpt(opt, pal->indentGuide, wxNullColour, false, false, false);

        if (it->second.m_Lexers == wxSCI_LEX_CPP)
        {
            for (unsigned int i = 0; i < it->second.m_Colours.GetCount(); ++i)
            {
                OptionColour* opt = it->second.m_Colours.Item(i);
                if (!opt || !opt->isStyle)
                    continue;
                if (opt->value == 34 || opt->value == 35 || opt->value == 37)
                    continue;

                switch (opt->value)
                {
                    case 0:
                        setOpt(opt, pal->fg, pal->bg, false, false, false);
                        break;
                    case 11:
                        opt->name = _("Identifier");
                        setOpt(opt, pal->variable, wxNullColour, false, false, false);
                        break;
                    case 1:
                    case 2:
                        setOpt(opt, pal->comment, wxNullColour, false, true, false);
                        break;
                    case 23:
                        setOpt(opt, pal->comment, wxNullColour, false, true, false);
                        break;
                    case 3:
                    case 15:
                    case 24:
                        setOpt(opt, pal->docComment, wxNullColour, opt->bold, opt->italics, opt->underlined);
                        break;
                    case 17:
                        setOpt(opt, pal->controlKw, wxNullColour, opt->bold, opt->italics, opt->underlined);
                        break;
                    case 18:
                        setOpt(opt, pal->braceBadFg, wxNullColour, opt->bold, opt->italics, opt->underlined);
                        break;
                    case 4:
                        setOpt(opt, pal->number, wxNullColour, opt->bold, opt->italics, opt->underlined);
                        break;
                    case 5:
                        setOpt(opt, pal->keyword, wxNullColour, false, opt->italics, opt->underlined);
                        break;
                    case 16:
                        setOpt(opt, pal->variable, wxNullColour, false, opt->italics, opt->underlined);
                        break;
                    case 19:
                        setOpt(opt, pal->typeClass, wxNullColour, false, opt->italics, opt->underlined);
                        break;
                    case 6:
                    case 12:
                    case 20:
                        setOpt(opt, pal->string, wxNullColour, opt->bold, opt->italics, opt->underlined);
                        break;
                    case 7:
                        setOpt(opt, opt->name.Lower().Contains(wxT("string")) ? pal->string : pal->character,
                               wxNullColour, opt->bold, opt->italics, opt->underlined);
                        break;
                    case 8:
                        setOpt(opt, pal->fg, wxNullColour, opt->bold, opt->italics, opt->underlined);
                        break;
                    case 9:
                        setOpt(opt, pal->preproc, wxNullColour, false, opt->italics, opt->underlined);
                        break;
                    case 10:
                        setOpt(opt, pal->operatorCol, wxNullColour, false, opt->italics, opt->underlined);
                        break;
                    case 50:
                        setOpt(opt, pal->inactiveFg, wxNullColour, false, true, false);
                        break;
                    default:
                        if (opt->value >= 64)
                            setOpt(opt, pal->inactiveFg, wxNullColour, opt->bold, opt->italics, opt->underlined);
                        break;
                }
            }

            struct SemanticStyleDef { int val; wxString name; wxColour col; };
            const SemanticStyleDef semanticDefs[] = {
                { 27, _("Escape sequence"),  pal->escapeSeq },
                { 28, _("Control keyword"),  pal->controlKw },
                { 29, _("Function call"),    pal->funcCol },
                { 30, _("Macro / constant"), pal->macroCol },
                { 31, _("Include header"),   pal->string }
            };
            for (const auto& sd : semanticDefs)
            {
                if (OptionColour* opt = GetOptionByValue(it->first, sd.val))
                {
                    opt->name = sd.name;
                    setOpt(opt, sd.col, wxNullColour, false, false, false);
                }
                else
                {
                    AddOption(it->first, sd.name, sd.val, sd.col, wxNullColour, false, false, false, true);
                }
            }
        }
        else
        {
            for (unsigned int i = 0; i < it->second.m_Colours.GetCount(); ++i)
            {
                OptionColour* opt = it->second.m_Colours.Item(i);
                if (!opt || !opt->isStyle)
                    continue;
                if (opt->value == 34 || opt->value == 35 || opt->value == 37)
                    continue;

                const wxString lowerName = opt->name.Lower();
                if (opt->value == 0 || opt->name == wxT("Default"))
                {
                    const wxColour backCol = (opt->value == 0) ? pal->bg : wxNullColour;
                    setOpt(opt, pal->fg, backCol, false, false, false);
                }
                else if (opt->value >= 64 || lowerName.Contains(wxT("inactive")))
                {
                    setOpt(opt, pal->inactiveFg, wxNullColour, opt->bold, opt->italics, opt->underlined);
                }
                else
                {
                    wxColour newBack = opt->back;
                    if (newBack == wxColour(255, 255, 255) || (pal->isDark && newBack.IsOk()))
                        newBack = wxNullColour;

                    wxColour newFore = opt->fore;
                    if (!pal->isDark)
                    {
                        if (!newFore.IsOk() || newFore == *wxBLACK)
                            newFore = pal->fg;
                    }
                    else
                    {
                        if (lowerName.Contains(wxT("doc")))
                            newFore = pal->docComment;
                        else if (lowerName.Contains(wxT("comment")))
                            newFore = pal->comment;
                        else if (lowerName.Contains(wxT("error")) || lowerName.Contains(wxT("bad")))
                            newFore = pal->braceBadFg;
                        else if (lowerName.Contains(wxT("char")))
                            newFore = pal->character;
                        else if (lowerName.Contains(wxT("string")) || lowerName.Contains(wxT("verbatim")) ||
                                 lowerName.Contains(wxT("cdata")) || lowerName.Contains(wxT("here")) ||
                                 lowerName.Contains(wxT("value")))
                            newFore = pal->string;
                        else if (lowerName.Contains(wxT("number")) || lowerName.Contains(wxT("numeric")))
                            newFore = pal->number;
                        else if (lowerName.Contains(wxT("preproc")) || lowerName.Contains(wxT("directive")) ||
                                 lowerName.Contains(wxT("include")))
                            newFore = pal->preproc;
                        else if (lowerName.Contains(wxT("operator")) || lowerName.Contains(wxT("symbol")))
                            newFore = pal->operatorCol;
                        else if (lowerName.Contains(wxT("class")) || lowerName.Contains(wxT("type")) ||
                                 lowerName.Contains(wxT("struct")) || lowerName.Contains(wxT("tag")))
                            newFore = pal->typeClass;
                        else if (lowerName.Contains(wxT("func")) || lowerName.Contains(wxT("definiton")) ||
                                 lowerName.Contains(wxT("method")))
                            newFore = pal->funcCol;
                        else if (lowerName.Contains(wxT("macro")) || lowerName.Contains(wxT("const")) ||
                                 lowerName.Contains(wxT("entity")) || lowerName.Contains(wxT("decorator")) ||
                                 lowerName.Contains(wxT("regex")))
                            newFore = pal->macroCol;
                        else if (lowerName.Contains(wxT("keyword")) || lowerName.Contains(wxT("instruction")) ||
                                 lowerName.Contains(wxT("command")) || lowerName.Contains(wxT("section")) ||
                                 lowerName.Contains(wxT("word")))
                            newFore = pal->keyword;
                        else if (lowerName.Contains(wxT("var")) || lowerName.Contains(wxT("scalar")) ||
                                 lowerName.Contains(wxT("param")) || lowerName.Contains(wxT("ident")) ||
                                 lowerName.Contains(wxT("attribute")))
                            newFore = pal->variable;
                        else if (!newFore.IsOk() ||
                                 (0.299 * newFore.Red() + 0.587 * newFore.Green() + 0.114 * newFore.Blue()) < 110.0)
                            newFore = pal->fg;
                    }
                    setOpt(opt, newFore, newBack, opt->bold, opt->italics, opt->underlined);
                }
            }
        }
    }
}

HighlightLanguage EditorColourSet::AddHighlightLanguage(int lexer, const wxString& name)
{
    if (   lexer < wxSCI_LEX_NULL
        || lexer >  wxSCI_LEX_LAST // this is a C::B extension to wxscintilla.h
        || name.IsEmpty() )
    {
        return HL_NONE;
    }

    // fix name to be XML compliant
    wxString newID;
    size_t pos = 0;
    while (pos < name.Length())
    {
        wxChar ch = name[pos];
        if      (wxIsalnum(ch) || ch == _T('_'))
            newID.Append(ch); // valid character
        else if (wxIsspace(ch))
            newID.Append(_T('_')); // convert spaces to underscores
        ++pos;
    }
    // make sure it's not starting with a number or underscore.
    // if it is, prepend an 'A'
    if (wxIsdigit(newID.GetChar(0)) || newID.GetChar(0) == _T('_'))
        newID.Prepend(_T('A'));

    if (GetHighlightLanguage(newID) != HL_NONE)
        return HL_NONE;

    m_Sets[newID].m_Langs = name;
    m_Sets[newID].m_Lexers = lexer;

    if (lexer == wxSCI_LEX_NULL && name == wxT("Plain text files"))
        m_PlainTextLexerID = newID;

    return newID;
}

HighlightLanguage EditorColourSet::GetHighlightLanguage(const wxString& name)
{
    for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
    {
        if (it->second.m_Langs.CmpNoCase(name) == 0)
            return it->first;
    }
    return HL_NONE;
}

// from scintilla lexer (wxSCI_LEX_*)
// Warning: the first one found is returned!
HighlightLanguage EditorColourSet::GetHighlightLanguage(int lexer)
{
    for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
    {
        if (it->second.m_Lexers == lexer)
            return it->first;
    }
    return HL_NONE;
}

// sorting helper function
static int CompareStringNoCase(const wxString& first, const wxString& second)
{
    return first.CmpNoCase(second);
}

wxArrayString EditorColourSet::GetAllHighlightLanguages()
{
    wxArrayString ret;
    for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
    {
        // Make sure to skip the "plain text files", because we don't want it in the list. We
        // manually add "Plain text" to the appropriate places.
        if (!it->second.m_Langs.IsEmpty() && it->first != m_PlainTextLexerID)
            ret.Add(it->second.m_Langs);
    }
    ret.Sort(CompareStringNoCase);
    return ret;
}

void EditorColourSet::UpdateOptionsWithSameName(HighlightLanguage lang, OptionColour* base)
{
    if (!base)
        return;
    // first find the index of this option
    int idx = -1;
    OptionSet& mset = m_Sets[lang];
    for (unsigned int i = 0; i < mset.m_Colours.GetCount(); ++i)
    {
        OptionColour* opt = mset.m_Colours.Item(i);
        if (opt == base)
        {
            idx = i;
            break;
        }
    }
    if (idx == -1)
        return;

    // now loop again, but update the other options with the same name
    for (unsigned int i = 0; i < mset.m_Colours.GetCount(); ++i)
    {
        if ((int)i == idx)
            continue; // skip the base option
        OptionColour* opt = mset.m_Colours.Item(i);
        if (!opt->name.Matches(base->name))
            continue;
        opt->fore       = base->fore;
        opt->back       = base->back;
        opt->bold       = base->bold;
        opt->italics    = base->italics;
        opt->underlined = base->underlined;
    }
}

bool EditorColourSet::AddOption(HighlightLanguage lang, OptionColour* option, bool checkIfExists)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;

    if (checkIfExists && GetOptionByValue(lang, option->value))
        return false;

    OptionColours& colours =  m_Sets[lang].m_Colours;
    colours.Add(new OptionColour(*option));
    return true;
}

void EditorColourSet::AddOption(HighlightLanguage lang,
                                const wxString&   name,
                                int               value,
                                wxColour          fore,
                                wxColour          back,
                                bool              bold,
                                bool              italics,
                                bool              underlined,
                                bool              isStyle)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;

    OptionColour* opt = new OptionColour;
    opt->name = name;
    opt->value = value;
    opt->fore = fore;
    opt->back = back;
    opt->bold = bold;
    opt->italics = italics;
    opt->underlined = underlined;
    opt->isStyle = isStyle;

    opt->originalfore = fore;
    opt->originalback = back;
    opt->originalbold = bold;
    opt->originalitalics = italics;
    opt->originalunderlined = underlined;
    opt->originalisStyle = isStyle;

    AddOption(lang, opt);
    delete opt;
}

OptionColour* EditorColourSet::GetOptionByName(HighlightLanguage lang, const wxString& name)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;

    OptionSet& mset = m_Sets[lang];
    for (unsigned int i = 0; i < mset.m_Colours.GetCount(); ++i)
    {
        OptionColour* opt = mset.m_Colours.Item(i);
        if (opt->name == name)
            return opt;
    }
    return nullptr;
}

OptionColour* EditorColourSet::GetOptionByValue(HighlightLanguage lang, int value)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;

    OptionSet& mset = m_Sets[lang];
    for (unsigned int i = 0; i < mset.m_Colours.GetCount(); ++i)
    {
        OptionColour* opt = mset.m_Colours.Item(i);
        if (opt->value == value)
            return opt;
    }
    return nullptr;
}

OptionColour* EditorColourSet::GetOptionByIndex(HighlightLanguage lang, int index)
{
    if (lang == HL_NONE)
        return m_Sets[m_PlainTextLexerID].m_Colours.Item(index);
    return m_Sets[lang].m_Colours.Item(index);
}

int EditorColourSet::GetOptionCount(HighlightLanguage lang)
{
    if (lang != HL_NONE)
        return m_Sets[lang].m_Colours.GetCount();
    else
        return m_Sets[m_PlainTextLexerID].m_Colours.GetCount();
}

// Encapsulate the getter for the default option. The default option
// is the option named "Default" and if there is no such option we use
// the option with value/index equal to 0.
OptionColour* EditorColourSet::GetDefaultOption(HighlightLanguage lang)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;

    OptionSet& mset = m_Sets[lang];
    OptionColour *defaultOpt = nullptr;
    for (size_t i = 0; i < mset.m_Colours.GetCount(); ++i)
    {
        OptionColour* opt = mset.m_Colours.Item(i);
        if (opt->name == wxT("Default"))
            return opt;
        if (opt->value == 0)
            defaultOpt = opt;
    }
    return defaultOpt;
}

void EditorColourSet::EnsureAllLexersLoaded()
{
    if (m_allLexersLoaded || Manager::IsBatchBuild())
        return;
    LoadAvailableSets(false);
    Load();
}

HighlightLanguage EditorColourSet::GetLanguageForFilename(const wxString& filename)
{
    // convert filename to lowercase first (m_FileMasks already contains
    // lowercase-only strings) and allow for filemasks like Makefile.*:
    wxString lfname = wxFileName(filename.Lower()).GetFullName();

    // first search in filemasks
    for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
    {
        for (unsigned int x = 0; x < it->second.m_FileMasks.GetCount(); ++x)
        {
            if (lfname.Matches(it->second.m_FileMasks.Item(x)))
                return it->first;
        }
    }
    if (!m_allLexersLoaded)
    {
        EnsureAllLexersLoaded();
        for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
        {
            for (unsigned int x = 0; x < it->second.m_FileMasks.GetCount(); ++x)
            {
                if (lfname.Matches(it->second.m_FileMasks.Item(x)))
                    return it->first;
            }
        }
    }
    // parse #! directive
    if ( wxFileExists(filename) )
    {
        wxFileInputStream input(filename);
        wxTextInputStream text(input);
        wxString line;
        if (input.IsOk() && !input.Eof() )
            line = text.ReadLine();
        if (!line.IsEmpty())
        {
            wxRegEx reSheBang("#![[:blank:]]*([a-zA-Z/]+)[[:blank:]]*([a-zA-Z/]*)");
            if (reSheBang.Matches(line))
            {
                wxString prog = reSheBang.GetMatch(line, 1);
                if (prog.EndsWith(wxT("env")))
                    prog = reSheBang.GetMatch(line, 2);
                if (prog.Find(wxT('/')) != wxNOT_FOUND)
                    prog = prog.AfterLast(wxT('/'));
                if (prog == wxT("sh"))
                    prog = wxT("bash");
                HighlightLanguage lang = GetHighlightLanguage(prog);
                if (lang !=  HL_NONE)
                    return lang;
            }
            else if (line.Trim().StartsWith(wxT("<?xml")))
                return GetHighlightLanguage(wxT("XML"));
        }
    }
    // standard headers
    const wxString cppNames = wxT("|"
            "algorithm|"  "atomic|"       "array|"              "bitset|"
            "chrono|"     "complex|"      "condition_variable|" "deque|"
            "exception|"  "fstream|"      "forward_list|"       "future|"
            "functional|" "hash_map|"     "hash_set|"           "initializer_list|"
            "iomanip|"    "ios|"          "iostream|"           "istream|"
            "iterator|"   "limits|"       "list|"               "locale|"
            "map|"        "memory|"       "mutex|"              "new|"
            "numeric|"    "ostream|"      "queue|"              "random|"
            "ratio|"      "regex|"        "set|"                "sstream|"
            "stack|"      "stdexcept|"    "streambuf|"          "string|"
            "strstream|"  "system_error|" "thread|"             "tuple|"
            "typeinfo|"   "type_traits|"  "unordered_map|"      "unordered_set|"
            "utility|"    "valarray|"     "vector|"

            "cassert|"   "cctype|"  "cerrno|"  "cfenv|"    "cfloat|"
            "cinttypes|" "ciso646|" "climits|" "clocale|"  "cmath|"
            "csetjmp|"   "csignal|" "cstdarg|" "cstdbool|" "cstddef|"
            "cstdint|"   "cstdio|"  "cstdlib|" "cstring|"  "ctgmath|"
            "ctime|"     "cuchar|"  "cwchar|"  "cwctype|"            );
    if (cppNames.Find(wxT("|") + lfname + wxT("|")) != wxNOT_FOUND)
        return GetHighlightLanguage(wxT("C/C++"));

    return HL_NONE;
}

wxString EditorColourSet::GetLanguageName(HighlightLanguage lang)
{
    if (lang != HL_NONE && lang != m_PlainTextLexerID)
    {
        wxString name = m_Sets[lang].m_Langs;
        if (!name.empty())
            return name;
    }

    return _("Plain text");
}

void EditorColourSet::DoApplyStyle(cbStyledTextCtrl* control, int value, OptionColour* option)
{
    // option->value is ignored here...
    // value is used instead
    if (option->fore != wxNullColour)
        control->StyleSetForeground(value, option->fore);
    if (option->back != wxNullColour)
        control->StyleSetBackground(value, option->back);
    control->StyleSetBold(value, option->bold);
    control->StyleSetItalic(value, option->italics);
    control->StyleSetUnderline(value, option->underlined);
}

HighlightLanguage EditorColourSet::Apply(cbEditor* editor, HighlightLanguage lang, bool colourise)
{
    if (!editor)
        return HL_NONE;

    if (lang == HL_AUTO)
        lang = GetLanguageForFilename(editor->GetFilename());

    const bool isC = (   Manager::Get()->GetConfigManager(wxT("editor"))->ReadBool(wxT("no_stl_in_c"), true)
                      && lang == GetHighlightLanguage(wxT("C/C++"))
                      && editor->GetFilename().Lower().EndsWith(wxT(".c")) );

    Apply(lang, editor->GetLeftSplitViewControl(),  isC, colourise);
    Apply(lang, editor->GetRightSplitViewControl(), isC, colourise);

    return lang;
}



// Encapsulate the getter for the default option. The default option
// is the option named "Default" and if there is no such option we use
// the option with value/index equal to 0.
static OptionColour* GetDefaultOption(OptionSet& mset)
{
    OptionColour *defaultOpt = nullptr;
    for (size_t i = 0; i < mset.m_Colours.GetCount(); ++i)
    {
        OptionColour* opt = mset.m_Colours.Item(i);
        if (opt->name == wxT("Default"))
            return opt;
        if (opt->value == 0)
            defaultOpt = opt;
    }
    return defaultOpt;
}

void EditorColourSet::Apply(HighlightLanguage lang, cbStyledTextCtrl* control, bool isC,
                            bool colourise)
{
    if (!control)
        return;

    if (lang == HL_NONE)
    {
        if (m_PlainTextLexerID.empty())
            return;
        lang = m_PlainTextLexerID;
    }

    // First we set the style for the "Default" style, then the call to StyleClearAll would
    // replicate it to all the other styles.
    OptionSet& mset = m_Sets[lang];
    OptionColour* defaults = ::GetDefaultOption(mset);
    if (defaults)
        DoApplyStyle(control, wxSCI_STYLE_DEFAULT, defaults);
    control->StyleClearAll();

    const EditorThemePalette* pal = ResolvePaletteForColourSet(m_Name);
    if (pal)
    {
        for (int s = 64; s < 128; ++s)
            control->StyleSetForeground(s, pal->inactiveFg);
    }

    control->SetLexer(mset.m_Lexers);

    // Calling StyleClearAll above clears the style for the line numbers, so we have to re-apply it.
    ColourManager *colours = Manager::Get()->GetColourManager();
    control->StyleSetForeground(wxSCI_STYLE_LINENUMBER, colours->GetColour(wxT("editor_linenumbers_fg")));
    control->StyleSetBackground(wxSCI_STYLE_LINENUMBER, colours->GetColour(wxT("editor_linenumbers_bg")));

    for (unsigned int i = 0; i < mset.m_Colours.GetCount(); ++i)
    {
        OptionColour* opt = mset.m_Colours.Item(i);

        if (opt->isStyle)
        {
            DoApplyStyle(control, opt->value, opt);
        }
        else
        {
            if (opt->value == cbHIGHLIGHT_LINE)
            {
                control->SetCaretLineBackground(opt->back);
            }
            else if (opt->value == cbSELECTION)
            {
                if (opt->back != wxNullColour)
                {
                    control->SetSelBackground(true, opt->back);
//                    Manager::Get()->GetConfigManager(_T("editor"))->Write(_T("/selection_colour"), opt->back);
                }
                else
                    control->SetSelBackground(false, wxColour(0xD9, 0xD9, 0xD9));

                if (opt->fore != wxNullColour)
                {
                    control->SetSelForeground(true, opt->fore);
//                    Manager::Get()->GetConfigManager(_T("editor"))->Write(_T("/selection_fgcolour"), opt->fore);
                }
                else
                    control->SetSelForeground(false, *wxBLACK);
            }
//            else
//            {
//                control->MarkerDefine(-opt->value, 1);
//                control->MarkerSetBackground(-opt->value, opt->back);
//            }
        }
    }
    for (int i = 0; i <= wxSCI_KEYWORDSET_MAX; ++i)
    {
        if (!isC || i != 1) // exclude stl highlights for C
            control->SetKeyWords(i, mset.m_Keywords[i]);
    }

    control->SetCaretForeground(colours->GetColour(wxT("editor_caret")));
    control->SetFoldMarginColour(true, colours->GetColour(wxT("editor_margin_chrome")));
    control->SetFoldMarginHiColour(true, colours->GetColour(wxT("editor_margin_chrome_highlight")));

    if (pal)
    {
        const wxColour calltipFg = (defaults && defaults->fore.IsOk()) ? defaults->fore : pal->fg;
        control->StyleSetForeground(wxSCI_STYLE_CALLTIP, calltipFg);
        control->StyleSetBackground(wxSCI_STYLE_CALLTIP, colours->GetColour(wxT("editor_linenumbers_bg")));

        const int foldMarkers[] = {
            wxSCI_MARKNUM_FOLDEREND, wxSCI_MARKNUM_FOLDEROPENMID, wxSCI_MARKNUM_FOLDERMIDTAIL,
            wxSCI_MARKNUM_FOLDERTAIL, wxSCI_MARKNUM_FOLDERSUB, wxSCI_MARKNUM_FOLDER,
            wxSCI_MARKNUM_FOLDEROPEN
        };
        const wxColour foldBgCol = colours->GetColour(wxT("editor_margin_chrome"));
        for (int m : foldMarkers)
        {
            control->MarkerSetForeground(m, pal->foldMarkerFg);
            control->MarkerSetBackground(m, foldBgCol);
        }

        if (mset.m_Lexers == wxSCI_LEX_CPP)
        {
            control->SetProperty(wxT("styling.within.preprocessor"), wxT("1"));
            control->SetProperty(wxT("lexer.cpp.escape.sequence"), wxT("1"));
            control->SetProperty(wxT("lexer.cpp.turbo.semantic"), wxT("1"));
            cbStyledTextCtrl::GetPreprocessorLexerStyles()[wxSCI_LEX_CPP].insert(31);
        }
    }
    else if (mset.m_Lexers == wxSCI_LEX_CPP)
    {
        control->SetProperty(wxT("styling.within.preprocessor"), wxT("0"));
        control->SetProperty(wxT("lexer.cpp.escape.sequence"), wxT("0"));
        control->SetProperty(wxT("lexer.cpp.turbo.semantic"), wxT("0"));
    }
#ifdef __WXMSW__
    const bool useDarkScroll = pal ? pal->isDark
                                   : Manager::Get()->GetConfigManager(_T("app"))->ReadBool(_T("/app_theme/is_dark"), false);
    ApplyScintillaScrollTheme(control, useDarkScroll);
#endif

    if (colourise)
        control->Colourise(0, -1); // the *most* important part!
}

void EditorColourSet::Save()
{
    // no need for syntax highlighting if batch building
    if (Manager::IsBatchBuild())
        return;

    wxString key;
    ConfigManager* cfg = Manager::Get()->GetConfigManager(_T("editor"));

    //FIXME: Commenting out the following line is no definite cure, but it hides the annoying disappearing colourset for now
    //NOTE (mandrav): uncommenting it doesn't seem to cause any trouble (at least now). What was the problem?
    cfg->DeleteSubPath(_T("/colour_sets/") + m_Name);

    // write the theme name
    cfg->Write(_T("/colour_sets/") + m_Name + _T("/name"), m_Name);

    for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
    {
        if (it->first == HL_NONE || it->first == HL_AUTO)
            continue;
        wxString lang = it->first;

        bool gsaved = false;

        key.Clear();
        key << _T("/colour_sets/") << m_Name << _T('/') << lang;
        for (unsigned int i = 0; i < it->second.m_Colours.GetCount(); ++i)
        {
            OptionColour* opt = it->second.m_Colours.Item(i);
            wxString tmpKey;
            tmpKey << key << _T("/style") << wxString::Format(_T("%u"), i);

            bool saved = false;

            if (opt->fore != opt->originalfore)
            {
                cfg->Write(tmpKey + _T("/fore"), opt->fore);
                saved = true;
            }
            if (opt->back != opt->originalback)
            {
                cfg->Write(tmpKey + _T("/back"), opt->back);
                saved = true;
            }
            if (opt->bold != opt->originalbold)
            {
                cfg->Write(tmpKey + _T("/bold"),       opt->bold);
                saved = true;
            }
            if (opt->italics != opt->originalitalics)
            {
                cfg->Write(tmpKey + _T("/italics"),    opt->italics);
                saved = true;
            }
            if (opt->underlined != opt->originalunderlined)
            {
                cfg->Write(tmpKey + _T("/underlined"), opt->underlined);
                saved = true;
            }
            if (opt->isStyle != opt->originalisStyle)
            {
                cfg->Write(tmpKey + _T("/isStyle"),    opt->isStyle);
                saved = true;
            }

            if (saved)
            {
                cfg->Write(tmpKey + _T("/name"), opt->name, true);
                gsaved = true;
            }
        }
        wxString tmpkey;
        for (int i = 0; i <= wxSCI_KEYWORDSET_MAX; ++i)
        {
            if (it->second.m_Keywords[i] != it->second.m_originalKeywords[i])
            {
                tmpkey.Printf(_T("%s/editor/keywords/set%d"), key.c_str(), i);
                cfg->Write(tmpkey, it->second.m_Keywords[i]);
                gsaved = true;
            }
        }
        tmpkey.Printf(_T("%s/editor/filemasks"), key.c_str());
        wxString tmparr = GetStringFromArray(it->second.m_FileMasks, _T(","));
        wxString tmparrorig = GetStringFromArray(it->second.m_originalFileMasks, _T(","));
        if (tmparr != tmparrorig)
        {
            cfg->Write(tmpkey, tmparr);
            gsaved = true;
        }

        if (gsaved)
            cfg->Write(key + _T("/name"), it->second.m_Langs);
    }
}

void EditorColourSet::Load()
{
    // no need for syntax highlighting if batch building
    if (Manager::IsBatchBuild())
        return;

    static bool s_notifiedUser = false;

    wxString key;
    ConfigManager* cfg = Manager::Get()->GetConfigManager(_T("editor"));

    // read the theme name
    m_Name = cfg->Read(_T("/colour_sets/") + m_Name + _T("/name"), m_Name);

    int x = 0;
    for (OptionSetsMap::iterator it = m_Sets.begin(); it != m_Sets.end(); ++it)
    {
        if (it->first == HL_NONE || it->first == HL_AUTO)
            continue;

        // look for old-style configuration
        key.Clear();
        key << _T("/colour_sets/") << m_Name << _T("/set") << wxString::Format(_T("%d"), x++);
        if (cfg->Exists(key + _T("/name")))
        {
            // old-style configuration
            // delete it and tell the user about it
            cfg->DeleteSubPath(key);
            if (!s_notifiedUser)
            {
                cbMessageBox(_("The way editor syntax highlighting configuration is saved, has changed.\n"
                                "Syntax highlighting for all supported languages will revert to defaults now.\n"
                                "We 're sorry for the inconvenience..."),
                                _("Information"),
                                wxICON_INFORMATION);
                s_notifiedUser = true;
            }
            continue;
        }
        // make sure we didn't create it accidentally
        cfg->DeleteSubPath(key);

        // new-style configuration key
        key.Clear();
        key << _T("/colour_sets/") << m_Name << _T('/') << it->first;
        if (!cfg->Exists(key + _T("/name")))
        {
            // make sure we didn't create it accidentally
            cfg->DeleteSubPath(key);
            continue;
        }

        for (unsigned int i = 0; i < it->second.m_Colours.GetCount(); ++i)
        {
            wxString tmpKey;
            tmpKey << key << _T("/style") << wxString::Format(_T("%u"), i);
            if (!cfg->Exists(tmpKey + _T("/name")))
            {
                // make sure we didn't create it accidentally
                cfg->DeleteSubPath(tmpKey);
                continue;
            }
            wxString name = cfg->Read(tmpKey + _T("/name"));
            for (size_t j = 0; j < it->second.m_Colours.GetCount(); ++j)
            {
                OptionColour* opt = it->second.m_Colours.Item(j);
                if (!opt || opt->name != name)
                    continue;

                if (cfg->Exists(tmpKey + _T("/fore")))
                    opt->fore = cfg->ReadColour(tmpKey     + _T("/fore"),       opt->fore);
                if (cfg->Exists(tmpKey + _T("/back")))
                    opt->back = cfg->ReadColour(tmpKey     + _T("/back"),       opt->back);
                if (cfg->Exists(tmpKey + _T("/bold")))
                    opt->bold = cfg->ReadBool(tmpKey       + _T("/bold"),       opt->bold);
                if (cfg->Exists(tmpKey + _T("/italics")))
                    opt->italics = cfg->ReadBool(tmpKey    + _T("/italics"),    opt->italics);
                if (cfg->Exists(tmpKey + _T("/underlined")))
                    opt->underlined = cfg->ReadBool(tmpKey + _T("/underlined"), opt->underlined);
                if (cfg->Exists(tmpKey + _T("/isStyle")))
                    opt->isStyle = cfg->ReadBool(tmpKey    + _T("/isStyle"),    opt->isStyle);
            }
        }
        wxString tmpkey;
        for (int i = 0; i <= wxSCI_KEYWORDSET_MAX; ++i)
        {
            tmpkey.Printf(_T("%s/editor/keywords/set%d"), key.c_str(), i);
            if (cfg->Exists(tmpkey))
                it->second.m_Keywords[i] = cfg->Read(tmpkey, wxEmptyString);
        }
        tmpkey.Printf(_T("%s/editor/filemasks"), key.c_str());
        if (cfg->Exists(tmpkey))
            it->second.m_FileMasks = GetArrayFromString(cfg->Read(tmpkey, wxEmptyString), _T(","));
    }
}

void EditorColourSet::Reset(HighlightLanguage lang)
{
    // no need for syntax highlighting if batch building
    if (Manager::IsBatchBuild())
        return;

    wxString key;
    key << _T("/colour_sets/") << m_Name << _T('/') << lang;
    if (Manager::Get()->GetConfigManager(_T("editor"))->Exists(key + _T("/name")))
        Manager::Get()->GetConfigManager(_T("editor"))->DeleteSubPath(key);

    ClearAllOptionColours();
    bool wasAllLoaded = m_allLexersLoaded;
    m_allLexersLoaded = false;
    LoadAvailableSets(true);
    if (wasAllLoaded)
        LoadAvailableSets(false);
    Load();
}

wxString& EditorColourSet::GetKeywords(HighlightLanguage lang, int idx)
{
    if (idx < 0 || idx > wxSCI_KEYWORDSET_MAX)
        idx = 0;
    return m_Sets[lang].m_Keywords[idx];
}

void EditorColourSet::SetKeywords(HighlightLanguage lang, int idx, const wxString& keywords)
{
    if (lang != HL_NONE && idx >=0 && idx <= wxSCI_KEYWORDSET_MAX)
    {
        wxString tmp(_T(' '), keywords.length()); // faster than using Alloc()

        const wxChar *src = keywords.c_str();
        wxStringCharType *dst = const_cast<wxStringCharType*>(tmp.wx_str());
        wxChar c;
        size_t len = 0;

        while ((c = *src))
        {
            ++src;
            if (c > _T(' '))
                *dst = c;
            else // white space
            {
                *dst = _T(' ');
                while (*src && *src < _T(' '))
                    ++src;
            }

            ++dst;
            ++len;
        }

        tmp.Truncate(len);

        OptionSet& mset = m_Sets[lang];
        mset.m_Keywords[idx] = tmp;
    }
}

const wxArrayString& EditorColourSet::GetFileMasks(HighlightLanguage lang)
{
    return m_Sets[lang].m_FileMasks;
}

void EditorColourSet::SetFileMasks(HighlightLanguage lang, const wxString& masks, const wxString& separator)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;

    m_Sets[lang].m_FileMasks = GetArrayFromString(masks.Lower(), separator);

    // let's add these filemasks in the file filters master list ;)
    FileFilters::Add(wxString::Format(_("%s files"), m_Sets[lang].m_Langs.c_str()), masks);
}

wxString EditorColourSet::GetSampleCode(HighlightLanguage lang, int* breakLine, int* debugLine, int* errorLine)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;
    OptionSet& mset = m_Sets[lang];
    if (breakLine)
        *breakLine = mset.m_BreakLine;
    if (debugLine)
        *debugLine = mset.m_DebugLine;
    if (errorLine)
        *errorLine = mset.m_ErrorLine;

    wxString shortname;
    if (mset.m_SampleCode.IsEmpty())
        shortname = _T("lexer_") + lang + _T(".sample");
    else
        shortname = mset.m_SampleCode;

    // user path first
    wxString path = ConfigManager::GetFolder(sdDataUser) + _T("/lexers/");
    if (wxFileExists(path + shortname))
        return path + shortname;
    else
    {
        // global path next
        path = ConfigManager::GetFolder(sdDataGlobal) + _T("/lexers/");
        if (wxFileExists(path + shortname))
            return path + shortname;
    }
    return wxEmptyString;
}

void EditorColourSet::SetSampleCode(HighlightLanguage lang, const wxString& sample, int breakLine, int debugLine, int errorLine)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;
    OptionSet& mset = m_Sets[lang];
    mset.m_SampleCode = sample;
    mset.m_BreakLine = breakLine;
    mset.m_DebugLine = debugLine;
    mset.m_ErrorLine = errorLine;
}

void EditorColourSet::SetCommentToken(HighlightLanguage lang, CommentToken token)
{
    if (lang == HL_NONE)
        lang = m_PlainTextLexerID;

    m_Sets[lang].comment = token;
}

CommentToken EditorColourSet::GetCommentToken(HighlightLanguage lang)
{
    CommentToken com;
    com.lineComment               = _T("");
    com.doxygenLineComment        = _T("");
    com.streamCommentStart        = _T("");
    com.streamCommentEnd          = _T("");
    com.doxygenStreamCommentStart = _T("");
    com.doxygenStreamCommentEnd   = _T("");
    com.boxCommentStart           = _T("");
    com.boxCommentMid             = _T("");
    com.boxCommentEnd             = _T("");

    if (lang != HL_NONE)
        com = m_Sets[lang].comment;

    return com;
}

void EditorColourSet::SetCaseSensitivity(HighlightLanguage lang, bool CaseSensitive)
{
    if ( lang == HL_NONE )
        lang = m_PlainTextLexerID;

    m_Sets[lang].m_CaseSensitive = CaseSensitive;
}

bool EditorColourSet::GetCaseSensitivity(HighlightLanguage lang)
{
    if ( lang == HL_NONE )
        lang = m_PlainTextLexerID;

    return m_Sets[lang].m_CaseSensitive;
}

void EditorColourSet::SetStringLexerStyles(HighlightLanguage lang, const std::set<int> &styles)
{
    if ( lang == HL_NONE )
        lang = m_PlainTextLexerID;

   cbStyledTextCtrl::GetStringLexerStyles()[m_Sets[lang].m_Lexers] = styles;
}

void EditorColourSet::SetCommentLexerStyles(HighlightLanguage lang, const std::set<int> &styles)
{
    if ( lang == HL_NONE )
        lang = m_PlainTextLexerID;

    cbStyledTextCtrl::GetCommentLexerStyles()[m_Sets[lang].m_Lexers] = styles;
}

void EditorColourSet::SetCharacterLexerStyles(HighlightLanguage lang, const std::set<int> &styles)
{
    if ( lang == HL_NONE )
        lang = m_PlainTextLexerID;

   cbStyledTextCtrl::GetCharacterLexerStyles()[m_Sets[lang].m_Lexers] = styles;
}

void EditorColourSet::SetPreprocessorLexerStyles(HighlightLanguage lang, const std::set<int> &styles)
{
    if ( lang == HL_NONE )
        lang = m_PlainTextLexerID;

   cbStyledTextCtrl::GetPreprocessorLexerStyles()[m_Sets[lang].m_Lexers] = styles;
}
