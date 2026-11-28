/*
 * This file is part of the Code::Blocks IDE and licensed under the GNU General Public License, version 3
 * http://www.gnu.org/licenses/gpl-3.0.html
 *
 * $Revision: 13293 $
 * $Id: startherepage.cpp 13293 2023-05-30 15:53:23Z mortenmacfly $
 * $HeadURL: https://svn.code.sf.net/p/codeblocks/code/branches/release-25.03/src/src/startherepage.cpp $
 */

#include <sdk.h>

#ifndef CB_PRECOMP
    #include <wx/dataobj.h>
    #include <wx/intl.h>
    #include <wx/utils.h>
    #include <wx/sizer.h>
    #include <wx/settings.h>

    #include <manager.h>
    #include <logmanager.h>
    #include <projectmanager.h>
    #include <templatemanager.h>
    #include <pluginmanager.h>
    #include <editormanager.h>
    #include <configmanager.h>
#endif

#include "startherepage.h"
#include "main.h"
#include "appglobals.h"
#include "cbcolourmanager.h"
#include "recentitemslist.h"

#include <wx/clipbrd.h>
#include <wx/docview.h>
#include <wx/wxhtml.h>

#ifdef __WXMSW__
    #include <wx/msw/wrapwin.h>
#endif

int idWin = wxNewId();

wxString GetStartHereTitle()
{
    return _("Start here");
}

class MyHtmlWin : public wxHtmlWindow
{
    public:
        MyHtmlWin(StartHerePage* parent, int id, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxDefaultSize, long style = wxHW_SCROLLBAR_AUTO)
            : wxHtmlWindow(parent, id, pos, size, style),
            m_pOwner(parent)
        {
        }

        void OnLinkClicked(const wxHtmlLinkInfo& link) override
        {
            if (m_pOwner)
            {
                if (!m_pOwner->LinkClicked(link))
                    wxLaunchDefaultBrowser(link.GetHref());
            }
        }
    private:
        StartHerePage* m_pOwner;
};

BEGIN_EVENT_TABLE(StartHerePage, EditorBase)
END_EVENT_TABLE()

namespace
{

wxString wrapText(const wxString &text, const wxString &textColour)
{
    return "<font color=\"" + textColour + "\">" + text + "</font>";
}

void ReplaceRecentProjectFiles(wxString &buf, const wxFileHistory &projects, const wxFileHistory &files,
                               const wxString &linkColour, const wxString &textColour)
{
    // replace history vars
    wxString links;

    links << "<table>\n<tr><td colspan=\"2\"><b>";
    links << wrapText(_("Recent projects"), textColour);
    links << "</b></td></tr>\n";
    if (projects.GetCount())
    {
        for (size_t i = 0; i < projects.GetCount(); ++i)
        {
            links << "<tr><td width=\"50\"><img alt=\"\" width=\"20\" src=\"blank.png\" />";
            links << wxString::Format("<a href=\"CB_CMD_DELETE_HISTORY_PROJECT_%zu\"><img alt=\"\" src=\"trash_16x16.png\" /></a>", i + 1);
            links << "<img alt=\"\"  width=\"10\" src=\"blank.png\" /></td><td width=\"10\">";
            links << "<a href=\"CB_CMD_OPEN_HISTORY_PROJECT_" << (i + 1) << "\">"
                  << "<font color=\"" << linkColour << "\">" << projects.GetHistoryFile(i)
                  << "</font></a>";
            links << "</td></tr>\n";
        }
    }
    else
    {
        links << "<tr><td style=\"width:2em;\"></td><td>&nbsp;&nbsp;&nbsp;&nbsp;";
        links << wrapText(_("No recent projects"), textColour);
        links << "</td></tr>\n";
    }

    links << "</table>\n<table>\n<tr><td colspan=\"2\"><b>";
    links << wrapText(_("Recent files"), textColour);
    links << "</b></td></tr>\n";
    if (files.GetCount())
    {
        for (size_t i = 0; i < files.GetCount(); ++i)
        {
            links << "<tr><td width=\"50\"><img alt=\"\" width=\"20\" src=\"blank.png\" />";
            links << wxString::Format("<a href=\"CB_CMD_DELETE_HISTORY_FILE_%zu\"><img alt=\"\" src=\"trash_16x16.png\" /></a>", i + 1);
            links << "<img alt=\"\"  width=\"10\" src=\"blank.png\" /></td><td width=\"10\">";
            links << "<a href=\"CB_CMD_OPEN_HISTORY_FILE_" << (i + 1) << "\">"
                  << "<font color=\"" << linkColour << "\">" << files.GetHistoryFile(i) << "</font></a>";
            links << "</td></tr>\n";
        }
    }
    else
    {
        links << "<tr><td style=\"width:2em;\"></td><td>&nbsp;&nbsp;&nbsp;&nbsp;";
        links << wrapText(_("No recent files"), textColour);
        links << "</td></tr>\n";
    }

    links << "</table>\n";


    // update page
    buf.Replace("CB_VAR_RECENT_FILES_AND_PROJECTS", links);
    buf.Replace("CB_TXT_NEW_PROJECT",    _("Create a new project"));
    buf.Replace("CB_TXT_OPEN_PROJECT",   _("Open an existing project"));
    buf.Replace("CB_TXT_VISIT_FORUMS",   _("Visit the Code::Blocks forums"));
    buf.Replace("CB_TXT_BUG_FEATURE",    _("Report a bug or request a new feature"));
    buf.Replace("CB_TXT_TIP_OF_THE_DAY", _("Tip of the Day"));
}

void CopyToClipboard(const wxString& text)
{
    if (wxTheClipboard->Open())
    {
        wxTheClipboard->SetData(new wxTextDataObject(text));
        wxTheClipboard->Close();
    }
}

#ifdef __WXMSW__
void SetStartPageScrollTheme(wxWindow* w, bool isDark)
{
    if (!w || !w->GetHWND())
        return;
    typedef HRESULT (WINAPI *SetWindowThemeFn)(HWND, LPCWSTR, LPCWSTR);
    static SetWindowThemeFn pFn = nullptr;
    static bool resolved = false;
    if (!resolved)
    {
        resolved = true;
        HMODULE hUx = ::GetModuleHandleW(L"uxtheme.dll");
        if (!hUx)
            hUx = ::LoadLibraryW(L"uxtheme.dll");
        if (hUx)
            pFn = reinterpret_cast<SetWindowThemeFn>(::GetProcAddress(hUx, "SetWindowTheme"));
    }
    if (pFn)
        pFn(reinterpret_cast<HWND>(w->GetHWND()), isDark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
}
#endif

wxString EscapeHtml(const wxString& in)
{
    wxString out = in;
    out.Replace("&", "&amp;");
    out.Replace("<", "&lt;");
    out.Replace(">", "&gt;");
    out.Replace("\"", "&quot;");
    return out;
}

wxColour BlendColours(const wxColour& a, const wxColour& b, int weightA, int weightB)
{
    const int total = weightA + weightB;
    return wxColour(
        static_cast<unsigned char>((a.Red() * weightA + b.Red() * weightB) / total),
        static_cast<unsigned char>((a.Green() * weightA + b.Green() * weightB) / total),
        static_cast<unsigned char>((a.Blue() * weightA + b.Blue() * weightB) / total));
}

wxColour ComputeCardColour(const wxColour& editorBg, const wxColour& panelBg,
                           const wxColour& chromeBg, bool isDark)
{
    if (panelBg.IsOk() && panelBg != editorBg)
        return panelBg;
    if (chromeBg.IsOk() && chromeBg != editorBg)
        return chromeBg;
    return isDark ? BlendColours(editorBg, *wxWHITE, 14, 1)
                  : BlendColours(editorBg, *wxBLACK, 18, 1);
}

wxColour ComputeReadableLinkColour(const wxColour& accent, bool isDark)
{
    const double luma = 0.2126 * accent.Red() + 0.7152 * accent.Green() + 0.0722 * accent.Blue();
    if (isDark && luma < 115.0)
        return BlendColours(accent, wxColour(0x9c, 0xdc, 0xfe), 3, 2);
    if (!isDark && luma > 165.0)
        return BlendColours(accent, wxColour(0x1f, 0x29, 0x37), 3, 2);
    return accent;
}

wxString BuildThemedStartHtml(const wxString& themeName, bool isDark,
                              const wxString& revInfo, bool safeMode,
                              const wxFileHistory& projects, const wxFileHistory& files,
                              const wxColour& editorBg, const wxColour& cardBg,
                              const wxColour& borderCol, const wxColour& fg,
                              const wxColour& brightFg, const wxColour& mutedFg,
                              const wxColour& linkCol)
{
    const wxString bgHex     = editorBg.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString cardHex   = cardBg.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString borderHex = borderCol.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString fgHex     = fg.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString brightHex = brightFg.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString mutedHex  = mutedFg.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString linkHex   = linkCol.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString rowBgHex  = BlendColours(cardBg, editorBg, 3, 1).GetAsString(wxC2S_HTML_SYNTAX);

    wxString html;
    html << "<!DOCTYPE html PUBLIC \"-//W3C//DTD HTML 4.01 Transitional//EN\">\n<html>\n<head>\n"
         << "<meta http-equiv=\"Content-Type\" content=\"text/html; charset=utf-8\">\n"
         << "<title>Code::Blocks Start Page</title>\n</head>\n"
         << "<body bgcolor=\"" << bgHex << "\" text=\"" << fgHex << "\" link=\"" << linkHex
         << "\" vlink=\"" << linkHex << "\" alink=\"" << brightHex << "\">\n"
         << "<br>\n"
         << "<table width=\"90%\" align=\"center\" border=\"0\" cellpadding=\"0\" cellspacing=\"0\">\n"
         << "<tr><td>\n";

    // Header
    html << "<table width=\"100%\" border=\"0\" cellpadding=\"6\" cellspacing=\"0\">\n"
         << "<tr>\n"
         << "  <td width=\"56\" valign=\"middle\"><a href=\"https://www.codeblocks.org/\"><img alt=\"\" width=\"46\" height=\"44\" src=\"cb.png\"></a></td>\n"
         << "  <td valign=\"middle\">\n"
         << "    <font size=\"6\" color=\"" << brightHex << "\"><b>Code::Blocks</b></font>&nbsp;&nbsp;"
         << "    <font size=\"5\" color=\"" << linkHex << "\"><b>25.03 Turbo</b></font><br>\n"
         << "    <a href=\"rev\"><font size=\"2\" color=\"" << mutedHex << "\">" << EscapeHtml(revInfo) << "</font></a>"
         << "    &nbsp;&nbsp;<font size=\"2\" color=\"" << mutedHex << "\">&bull;&nbsp;Theme: </font>"
         << "    <font size=\"2\" color=\"" << linkHex << "\"><b>" << EscapeHtml(themeName) << "</b></font>\n";
    if (safeMode)
        html << "&nbsp;&nbsp;<font size=\"2\" color=\"#f14c4c\"><b>[" << _("SAFE MODE") << "]</b></font>\n";
    html << "  </td>\n"
         << "</tr>\n</table>\n<br>\n";

    // Two-column main grid
    html << "<table width=\"100%\" border=\"0\" cellpadding=\"0\" cellspacing=\"0\">\n<tr valign=\"top\">\n";

    // Left Column (Start + Shortcuts)
    html << "<td width=\"42%\">\n"
         // Card 1: Start
         << "<table width=\"100%\" border=\"0\" cellpadding=\"1\" cellspacing=\"0\" bgcolor=\"" << borderHex << "\"><tr><td>\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"12\" cellspacing=\"0\" bgcolor=\"" << cardHex << "\"><tr><td>\n"
         << "<font size=\"4\" color=\"" << brightHex << "\"><b>" << _("Start") << "</b></font><br><br>\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"5\" cellspacing=\"0\">\n"
         << "  <tr><td width=\"34\" align=\"center\" valign=\"middle\"><a href=\"CB_CMD_NEW_PROJECT\"><img alt=\"\" width=\"24\" height=\"22\" src=\"new.png\"></a></td>\n"
         << "      <td valign=\"middle\"><a href=\"CB_CMD_NEW_PROJECT\"><font size=\"3\" color=\"" << linkHex << "\"><b>" << _("Create a new project") << "</b></font></a></td></tr>\n"
         << "  <tr><td width=\"34\" align=\"center\" valign=\"middle\"><a href=\"CB_CMD_OPEN_PROJECT\"><img alt=\"\" width=\"24\" height=\"24\" src=\"open.png\"></a></td>\n"
         << "      <td valign=\"middle\"><a href=\"CB_CMD_OPEN_PROJECT\"><font size=\"3\" color=\"" << linkHex << "\"><b>" << _("Open an existing project") << "</b></font></a></td></tr>\n"
         << "  <tr><td width=\"34\" align=\"center\" valign=\"middle\"><a href=\"CB_CMD_TIP_OF_THE_DAY\"><img alt=\"\" width=\"18\" height=\"25\" src=\"tip.png\"></a></td>\n"
         << "      <td valign=\"middle\"><a href=\"CB_CMD_TIP_OF_THE_DAY\"><font size=\"3\" color=\"" << linkHex << "\"><b>" << _("Tip of the Day") << "</b></font></a></td></tr>\n"
         << "</table>\n"
         << "</td></tr></table>\n</td></tr></table>\n<br>\n";

    // Card 2: Turbo Shortcuts
    html << "<table width=\"100%\" border=\"0\" cellpadding=\"1\" cellspacing=\"0\" bgcolor=\"" << borderHex << "\"><tr><td>\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"12\" cellspacing=\"0\" bgcolor=\"" << cardHex << "\"><tr><td>\n"
         << "<font size=\"4\" color=\"" << brightHex << "\"><b>" << _("Turbo Shortcuts") << "</b></font><br><br>\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"4\" cellspacing=\"0\">\n"
         << "  <tr><td width=\"115\"><code><font color=\"" << linkHex << "\">F6</font></code></td><td><font color=\"" << fgHex << "\">" << _("Run CP Test") << "</font></td></tr>\n"
         << "  <tr><td><code><font color=\"" << linkHex << "\">Alt+Shift+T</font></code></td><td><font color=\"" << fgHex << "\">" << _("CP Test Runner pane") << "</font></td></tr>\n"
         << "  <tr><td><code><font color=\"" << linkHex << "\">Ctrl+J</font></code></td><td><font color=\"" << fgHex << "\">" << _("Expand Abbreviation") << "</font></td></tr>\n"
         << "  <tr><td><code><font color=\"" << linkHex << "\">Ctrl+Shift+Q</font></code></td><td><font color=\"" << fgHex << "\">" << _("Exit Completely") << "</font></td></tr>\n"
         << "  <tr><td><code><font color=\"" << linkHex << "\">View &rarr; App Theme</font></code></td><td><font color=\"" << fgHex << "\">" << _("30 Dark & Light themes") << "</font></td></tr>\n"
         << "</table>\n"
         << "</td></tr></table>\n</td></tr></table>\n"
         << "</td>\n";

    // Column gap
    html << "<td width=\"3%\">&nbsp;</td>\n";

    // Right Column (Recent Projects & Recent Files)
    html << "<td width=\"55%\">\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"1\" cellspacing=\"0\" bgcolor=\"" << borderHex << "\"><tr><td>\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"12\" cellspacing=\"0\" bgcolor=\"" << cardHex << "\"><tr><td>\n"
         << "<font size=\"4\" color=\"" << brightHex << "\"><b>" << _("Recent projects") << "</b></font><br><br>\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"4\" cellspacing=\"0\">\n";
    if (projects.GetCount() > 0)
    {
        for (size_t i = 0; i < projects.GetCount(); ++i)
        {
            const wxString rowBg = (i % 2 == 0) ? rowBgHex : cardHex;
            html << "  <tr bgcolor=\"" << rowBg << "\">"
                 << "<td width=\"24\" align=\"center\" valign=\"middle\"><a href=\"CB_CMD_DELETE_HISTORY_PROJECT_" << (i + 1)
                 << "\"><img alt=\"\" src=\"trash_16x16.png\"></a></td>"
                 << "<td valign=\"middle\"><a href=\"CB_CMD_OPEN_HISTORY_PROJECT_" << (i + 1)
                 << "\"><font color=\"" << linkHex << "\">" << EscapeHtml(projects.GetHistoryFile(i)) << "</font></a></td></tr>\n";
        }
    }
    else
    {
        html << "  <tr><td><font color=\"" << mutedHex << "\">" << _("No recent projects") << "</font></td></tr>\n";
    }
    html << "</table>\n<br>\n"
         << "<font size=\"4\" color=\"" << brightHex << "\"><b>" << _("Recent files") << "</b></font><br><br>\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"4\" cellspacing=\"0\">\n";
    if (files.GetCount() > 0)
    {
        for (size_t i = 0; i < files.GetCount(); ++i)
        {
            const wxString rowBg = (i % 2 == 0) ? rowBgHex : cardHex;
            html << "  <tr bgcolor=\"" << rowBg << "\">"
                 << "<td width=\"24\" align=\"center\" valign=\"middle\"><a href=\"CB_CMD_DELETE_HISTORY_FILE_" << (i + 1)
                 << "\"><img alt=\"\" src=\"trash_16x16.png\"></a></td>"
                 << "<td valign=\"middle\"><a href=\"CB_CMD_OPEN_HISTORY_FILE_" << (i + 1)
                 << "\"><font color=\"" << linkHex << "\">" << EscapeHtml(files.GetHistoryFile(i)) << "</font></a></td></tr>\n";
        }
    }
    else
    {
        html << "  <tr><td><font color=\"" << mutedHex << "\">" << _("No recent files") << "</font></td></tr>\n";
    }
    html << "</table>\n"
         << "</td></tr></table>\n</td></tr></table>\n"
         << "</td>\n</tr>\n</table>\n<br>\n";

    // Footer
    html << "<hr size=\"1\" color=\"" << borderHex << "\">\n"
         << "<table width=\"100%\" border=\"0\" cellpadding=\"4\" cellspacing=\"0\">\n<tr>\n"
         << "  <td align=\"left\"><font size=\"2\" color=\"" << mutedHex << "\">&copy; 2004 - 2025, The "
         << "<a href=\"https://www.codeblocks.org/\"><font color=\"" << linkHex << "\">Code::Blocks</font></a> Team.</font></td>\n"
         << "  <td align=\"right\"><font size=\"2\">"
         << "<a href=\"https://forums.codeblocks.org/\"><font color=\"" << linkHex << "\">" << _("Visit the Code::Blocks forums") << "</font></a>"
         << "&nbsp;&nbsp;<font color=\"" << mutedHex << "\">&bull;</font>&nbsp;&nbsp;"
         << "<a href=\"https://sourceforge.net/p/codeblocks/tickets/\"><font color=\"" << linkHex << "\">" << _("Report a bug or request a new feature") << "</font></a>"
         << "</font></td>\n"
         << "</tr>\n</table>\n";

    html << "</td></tr>\n</table>\n</body>\n</html>\n";
    return html;
}

} // anonymous namespace

StartHerePage::StartHerePage(wxEvtHandler* owner, const RecentItemsList &projects,
                             const RecentItemsList &files, wxWindow* parent)
    : EditorBase(parent, GetStartHereTitle(), true),
    m_pOwner(owner),
    m_projects(projects),
    m_files(files)
{
    RegisterColours();

    //ctor
    wxBoxSizer* bs = new wxBoxSizer(wxVERTICAL);

    // avoid gtk-critical because of sizes less than -1 (can happen with wxAuiNotebook/cbAuiNotebook)
    wxSize size = GetSize();
    size.x = std::max(size.x, -1);
    size.y = std::max(size.y, -1);

    m_pWin = new MyHtmlWin(this, idWin, wxPoint(0, 0), size);

    // set default font sizes based on system default font size

    /* NOTE (mandrav#1#): wxWidgets documentation on wxHtmlWindow::SetFonts(),
    states that the sizes array accepts values from -2 to +4.
    My tests (under linux at least) have showed that it actually
    expects real point sizes. */

    wxFont systemFont = wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT);
    int sizes[7];
    for (int i = 0; i < 7; ++i)
        sizes[i] = systemFont.GetPointSize();

    m_pWin->SetFonts(wxEmptyString, wxEmptyString, sizes);

    const wxString filePath(ConfigManager::ReadDataPath());

    // Load an empty page just for setting the default image path.
    // Loading start_here.html instead is slow and generates errors in the debug log
    // because the colour macros have not been translated yet
    m_pWin->LoadPage(filePath+"/start_here.zip#zip:empty_page.html");

    // Read the file so we can perform some search and replace
    wxString buf;
    wxFileSystem* fs = new wxFileSystem;
    wxFSFile* f = fs->OpenFile(filePath+"/start_here.zip#zip:start_here.html");
    if (f)
    {
        char tmp[1024];

        wxInputStream* is = f->GetStream();
        while (!is->Eof() && is->CanRead())
        {
            memset(tmp, 0, sizeof(tmp));
            is->Read(tmp, sizeof(tmp) - 1);
            buf << cbC2U((const char*)tmp);
        }

        delete f;
    }
    else
        buf = _("<html><body><h1>Welcome to Code::Blocks!</h1><br>The default start page seems to be missing...</body></html>");

    delete fs;

#if defined(_LP64) || defined(_WIN64)
    const int bit_type = 64;
#else
    const int bit_type = 32;
#endif

    revInfo.Printf("%s (%s)   ", appglobals::AppActualVersionVerb, ConfigManager::GetSvnDate());

#if defined(__clang__)
    revInfo += wxString::Format("clang %d.%d.%d ", __clang_major__, __clang_minor__, __clang_patchlevel__);
#elif defined(__GNUC__)
    revInfo += wxString::Format("gcc %d.%d.%d ", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
#endif
    revInfo += wxString::Format("%s/%s - %d bit", appglobals::AppPlatform,
                                appglobals::AppWXAnsiUnicode, bit_type);

    // perform var substitution
    buf.Replace("CB_VAR_REVISION_INFO", revInfo);
    buf.Replace("CB_VAR_VERSION_VERB", appglobals::AppActualVersionVerb);
    buf.Replace("CB_VAR_VERSION", appglobals::AppActualVersion);
    buf.Replace("CB_SAFE_MODE", PluginManager::GetSafeMode() ? _("SAFE MODE") : wxString());

    m_OriginalPageContent = buf; // keep a copy of original for Reload()
    Reload();

    bs->Add(m_pWin, 1, wxEXPAND);
    SetSizer(bs);
    SetAutoLayout(true);
}

StartHerePage::~StartHerePage()
{
    //dtor
    //m_pWin->Destroy();
}

void StartHerePage::RegisterColours()
{
    static bool inited = false;
    if (inited)
        return;
    inited = true;

    ColourManager* cm = Manager::Get()->GetColourManager();
    cm->RegisterColour(_("Start here page"), _("Background colour"), "start_here_background",
                       wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));
    cm->RegisterColour(_("Start here page"), _("Link colour"), "start_here_link", *wxBLUE);
    cm->RegisterColour(_("Start here page"), _("Text colour"), "start_here_text",
                       wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
}

void StartHerePage::Reload()
{
    // Called every time something in the history changes or theme switches.
    ConfigManager* appCfg = Manager::Get()->GetConfigManager("app");
    const wxString themeId = appCfg ? appCfg->Read("/app_theme/id", "one_dark_pro") : wxString("one_dark_pro");

    wxFont systemFont = wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT);
    const int basePt = systemFont.GetPointSize();

    if (themeId == "classic_light")
    {
        int sizes[7];
        for (int i = 0; i < 7; ++i)
            sizes[i] = basePt;
        m_pWin->SetFonts(wxEmptyString, wxEmptyString, sizes);
        SetBackgroundColour(wxNullColour);
        m_pWin->SetBackgroundColour(wxNullColour);
#ifdef __WXMSW__
        SetStartPageScrollTheme(m_pWin, false);
#endif

        wxString buf = m_OriginalPageContent;
        ColourManager* cm = Manager::Get()->GetColourManager();
        const wxString& backgroundColour = cm->GetColour("start_here_background").GetAsString(wxC2S_HTML_SYNTAX);
        const wxString& linkColour       = cm->GetColour("start_here_link").GetAsString(wxC2S_HTML_SYNTAX);
        const wxString& textColour       = cm->GetColour("start_here_text").GetAsString(wxC2S_HTML_SYNTAX);

        ReplaceRecentProjectFiles(buf, *m_projects.GetFileHistory(), *m_files.GetFileHistory(), linkColour, textColour);
        buf.Replace("CB_BODY_BGCOLOUR", backgroundColour);
        buf.Replace("CB_LINK_COLOUR",   linkColour);
        buf.Replace("CB_TEXT_COLOUR",   textColour);

        int x, y;
        m_pWin->GetViewStart(&x, &y);
        m_pWin->SetPage(buf);
        m_pWin->Scroll(x, y);
        return;
    }

    const bool isDark = appCfg ? appCfg->ReadBool("/app_theme/is_dark", true) : true;
    const wxString themeName = appCfg ? appCfg->Read("/app_theme/name", "One Dark Pro") : wxString("One Dark Pro");
    const wxColour defEditorBg = isDark ? wxColour(0x28, 0x2c, 0x34) : wxColour(0xff, 0xff, 0xff);
    const wxColour defPanelBg  = isDark ? wxColour(0x1e, 0x21, 0x27) : wxColour(0xf8, 0xf8, 0xf8);
    const wxColour defChromeBg = isDark ? wxColour(0x21, 0x25, 0x2b) : wxColour(0xf3, 0xf3, 0xf3);
    const wxColour defBorder   = isDark ? wxColour(0x33, 0x38, 0x42) : wxColour(0xe0, 0xe0, 0xe0);
    const wxColour defFg       = isDark ? wxColour(0xab, 0xb2, 0xbf) : wxColour(0x33, 0x33, 0x33);
    const wxColour defBrightFg = isDark ? wxColour(0xe6, 0xed, 0xf3) : wxColour(0x11, 0x11, 0x11);
    const wxColour defMutedFg  = isDark ? wxColour(0x7f, 0x84, 0x8e) : wxColour(0x6e, 0x6e, 0x6e);
    const wxColour defAccent   = isDark ? wxColour(0x61, 0xaf, 0xef) : wxColour(0x00, 0x5f, 0xb8);

    const wxColour editorBg  = appCfg ? appCfg->ReadColour("/app_theme/editor_bg", defEditorBg) : defEditorBg;
    const wxColour panelBg   = appCfg ? appCfg->ReadColour("/app_theme/panel_bg", defPanelBg) : defPanelBg;
    const wxColour chromeBg  = appCfg ? appCfg->ReadColour("/app_theme/chrome_bg", defChromeBg) : defChromeBg;
    const wxColour borderCol = appCfg ? appCfg->ReadColour("/app_theme/border", defBorder) : defBorder;
    const wxColour fg        = appCfg ? appCfg->ReadColour("/app_theme/fg", defFg) : defFg;
    const wxColour brightFg  = appCfg ? appCfg->ReadColour("/app_theme/bright_fg", defBrightFg) : defBrightFg;
    const wxColour mutedFg   = appCfg ? appCfg->ReadColour("/app_theme/muted_fg", defMutedFg) : defMutedFg;
    const wxColour accent    = appCfg ? appCfg->ReadColour("/app_theme/accent", defAccent) : defAccent;

    const wxColour cardBg  = ComputeCardColour(editorBg, panelBg, chromeBg, isDark);
    const wxColour linkCol = ComputeReadableLinkColour(accent, isDark);

    int sizes[7] = {
        std::max(7, basePt - 2),
        std::max(8, basePt - 1),
        basePt,
        basePt + 1,
        basePt + 3,
        basePt + 6,
        basePt + 9
    };
#ifdef __WXMSW__
    m_pWin->SetFonts("Segoe UI", "Consolas", sizes);
    SetStartPageScrollTheme(m_pWin, isDark);
#else
    m_pWin->SetFonts(wxEmptyString, wxEmptyString, sizes);
#endif
    SetBackgroundColour(editorBg);
    SetForegroundColour(fg);
    m_pWin->SetBackgroundColour(editorBg);
    m_pWin->SetForegroundColour(fg);

    const wxString buf = BuildThemedStartHtml(
        themeName, isDark, revInfo, PluginManager::GetSafeMode(),
        *m_projects.GetFileHistory(), *m_files.GetFileHistory(),
        editorBg, cardBg, borderCol, fg, brightFg, mutedFg, linkCol);

    int x, y;
    m_pWin->GetViewStart(&x, &y);
    m_pWin->SetPage(buf);
    m_pWin->Scroll(x, y);
}

bool StartHerePage::LinkClicked(const wxHtmlLinkInfo& link)
{
    //If it's already loading something, stop here
    if (Manager::Get()->GetProjectManager()->IsLoading())
        return true;

    if (!m_pOwner)
        return true;

    wxString href = link.GetHref();
    if (href.StartsWith("CB_CMD_"))
    {
        wxCommandEvent evt(wxEVT_COMMAND_MENU_SELECTED, idStartHerePageLink);
        evt.SetString(link.GetHref());
        wxPostEvent(m_pOwner, evt);
        return true;
    }

    if (   href.IsSameAs("https://www.codeblocks.org/")
        || href.StartsWith("https://sourceforge.net/p/codeblocks/tickets"))
    {
        CopyToClipboard(revInfo);
        return false;
    }

    if (href.IsSameAs("rev"))
    {
        CopyToClipboard(revInfo);
        return true;
    }

    return false;
}
