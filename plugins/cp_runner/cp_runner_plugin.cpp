/*
 * Competitive Programming Test Runner plugin for Code::Blocks 25.03 Turbo
 */

#include "sdk_precomp.h"

#ifndef CB_PRECOMP
    #include <wx/app.h>
    #include <wx/button.h>
    #include <wx/datetime.h>
    #include <wx/file.h>
    #include <wx/filedlg.h>
    #include <wx/filename.h>
    #include <wx/font.h>
    #include <wx/menu.h>
    #include <wx/panel.h>
    #include <wx/sizer.h>
    #include <wx/stattext.h>
    #include <wx/textctrl.h>
    #include <wx/utils.h>
    #include "cbplugin.h"
    #include "cbproject.h"
    #include "cbeditor.h"
    #include "compiler.h"
    #include "compilerfactory.h"
    #include "configmanager.h"
    #include "editormanager.h"
    #include "globals.h"
    #include "logmanager.h"
    #include "macrosmanager.h"
    #include "manager.h"
    #include "pluginmanager.h"
    #include "projectbuildtarget.h"
    #include "projectmanager.h"
    #include "sdk_events.h"
#endif

#include <wx/msw/wrapwin.h>
#include <psapi.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace
{

const DWORD kDefaultTimeLimitMs = 2500;
const size_t kMaxCapturedBytes = 512 * 1024;

struct ProcessRunResult
{
    bool started = false;
    bool timedOut = false;
    bool cancelled = false;
    DWORD win32Error = 0;
    DWORD exitCode = 0;
    double elapsedMs = 0.0;
    double peakMemoryMB = 0.0;
    std::string stdOut;
    std::string stdErr;
};

static std::wstring QuoteWideArg(const std::wstring& arg)
{
    if (!arg.empty() && arg.find_first_of(L" \t\"") == std::wstring::npos)
        return arg;
    std::wstring out = L"\"";
    for (wchar_t ch : arg)
    {
        if (ch == L'"')
            out += L"\\\"";
        else
            out += ch;
    }
    out += L"\"";
    return out;
}

static void ReadPipeAll(HANDLE hPipe, std::string* out)
{
    char buf[8192];
    DWORD bytesRead = 0;
    bool truncated = false;
    while (ReadFile(hPipe, buf, sizeof(buf), &bytesRead, nullptr) && bytesRead > 0)
    {
        if (!truncated)
        {
            if (out->size() + bytesRead <= kMaxCapturedBytes)
            {
                out->append(buf, bytesRead);
            }
            else
            {
                size_t avail = (kMaxCapturedBytes > out->size()) ? (kMaxCapturedBytes - out->size()) : 0;
                if (avail > 0)
                    out->append(buf, avail);
                out->append("\n...[output truncated at 512 KB]...\n");
                truncated = true;
            }
        }
    }
}

static ProcessRunResult ExecuteWinProcess(const std::wstring& exePath,
                                          const std::wstring& cmdLine,
                                          const std::wstring& workDir,
                                          const std::string& stdinUtf8,
                                          DWORD timeoutMs,
                                          const std::atomic<bool>& cancelFlag)
{
    ProcessRunResult res;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE inRead = nullptr, inWrite = nullptr;
    HANDLE outRead = nullptr, outWrite = nullptr;
    HANDLE errRead = nullptr, errWrite = nullptr;

    if (!CreatePipe(&inRead, &inWrite, &sa, 0) ||
        !CreatePipe(&outRead, &outWrite, &sa, 0) ||
        !CreatePipe(&errRead, &errWrite, &sa, 0))
    {
        res.win32Error = GetLastError();
        if (inRead) CloseHandle(inRead);
        if (inWrite) CloseHandle(inWrite);
        if (outRead) CloseHandle(outRead);
        if (outWrite) CloseHandle(outWrite);
        if (errRead) CloseHandle(errRead);
        if (errWrite) CloseHandle(errWrite);
        return res;
    }

    SetHandleInformation(inWrite, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(errRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = inRead;
    si.hStdOutput = outWrite;
    si.hStdError = errWrite;

    PROCESS_INFORMATION pi{};
    std::wstring mutableCmd = cmdLine;
    const wchar_t* cwdPtr = workDir.empty() ? nullptr : workDir.c_str();

    LARGE_INTEGER freq{}, t0{}, t1{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);

    BOOL ok = CreateProcessW(
        exePath.empty() ? nullptr : exePath.c_str(),
        mutableCmd.empty() ? nullptr : &mutableCmd[0],
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        cwdPtr,
        &si,
        &pi);

    CloseHandle(inRead);
    CloseHandle(outWrite);
    CloseHandle(errWrite);

    if (!ok)
    {
        res.win32Error = GetLastError();
        CloseHandle(inWrite);
        CloseHandle(outRead);
        CloseHandle(errRead);
        return res;
    }

    res.started = true;

    std::thread outThread([&]() { ReadPipeAll(outRead, &res.stdOut); });
    std::thread errThread([&]() { ReadPipeAll(errRead, &res.stdErr); });
    std::thread inThread([&]() {
        size_t offset = 0;
        while (offset < stdinUtf8.size())
        {
            DWORD chunk = static_cast<DWORD>(std::min<size_t>(65536, stdinUtf8.size() - offset));
            DWORD written = 0;
            if (!WriteFile(inWrite, stdinUtf8.data() + offset, chunk, &written, nullptr) || written == 0)
                break;
            offset += written;
        }
        CloseHandle(inWrite);
    });

    for (;;)
    {
        DWORD waitRc = WaitForSingleObject(pi.hProcess, 25);
        if (waitRc == WAIT_OBJECT_0)
            break;

        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double ms = static_cast<double>(now.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);

        if (cancelFlag.load())
        {
            res.cancelled = true;
            TerminateProcess(pi.hProcess, 137);
            WaitForSingleObject(pi.hProcess, 1000);
            break;
        }
        if (timeoutMs > 0 && ms >= static_cast<double>(timeoutMs))
        {
            res.timedOut = true;
            TerminateProcess(pi.hProcess, 124);
            WaitForSingleObject(pi.hProcess, 1000);
            break;
        }
    }

    QueryPerformanceCounter(&t1);
    res.elapsedMs = static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);

    GetExitCodeProcess(pi.hProcess, &res.exitCode);

    PROCESS_MEMORY_COUNTERS pmc{};
    if (GetProcessMemoryInfo(pi.hProcess, &pmc, sizeof(pmc)))
    {
        res.peakMemoryMB = static_cast<double>(pmc.PeakWorkingSetSize) / (1024.0 * 1024.0);
    }

    if (inThread.joinable()) inThread.join();
    if (outThread.joinable()) outThread.join();
    if (errThread.joinable()) errThread.join();

    CloseHandle(outRead);
    CloseHandle(errRead);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    return res;
}

static wxString NormalizeForCompare(const wxString& text)
{
    wxString norm = text;
    norm.Replace("\r\n", "\n");
    norm.Replace("\r", "\n");

    std::vector<wxString> lines;
    size_t start = 0;
    while (start <= norm.length())
    {
        int pos = norm.find('\n', start);
        wxString line;
        if (pos == wxNOT_FOUND)
        {
            line = norm.Mid(start);
            start = norm.length() + 1;
        }
        else
        {
            line = norm.Mid(start, static_cast<size_t>(pos) - start);
            start = static_cast<size_t>(pos) + 1;
        }
        while (!line.empty())
        {
            wxUniChar last = line.Last();
            if (last == ' ' || last == '\t')
                line.RemoveLast();
            else
                break;
        }
        lines.push_back(line);
    }

    while (!lines.empty() && lines.back().empty())
        lines.pop_back();

    wxString out;
    for (size_t i = 0; i < lines.size(); ++i)
    {
        if (i > 0) out += '\n';
        out += lines[i];
    }
    return out;
}

static wxString BytesToWx(const std::string& bytes)
{
    if (bytes.empty())
        return wxEmptyString;
    wxString s = wxString::FromUTF8(bytes.data(), bytes.size());
    if (s.empty() && !bytes.empty())
        s = wxString(bytes.c_str(), wxConvLocal);
    return s;
}

const int idMenuRunCpTest    = wxNewId();
const int idMenuViewCpPane   = wxNewId();
const int idBtnBuildAndRun   = wxNewId();
const int idBtnRunOnly       = wxNewId();
const int idBtnLoadInput     = wxNewId();
const int idBtnClear         = wxNewId();

} // namespace

class CpRunnerPanel : public wxPanel
{
public:
    explicit CpRunnerPanel(wxWindow* parent)
        : wxPanel(parent, wxID_ANY)
    {
        wxBoxSizer* root = new wxBoxSizer(wxVERTICAL);

        // Top control & verdict bar
        wxBoxSizer* topBar = new wxBoxSizer(wxHORIZONTAL);
        m_BtnBuildRun = new wxButton(this, idBtnBuildAndRun, _("Build && Run (F6)"));
        m_BtnRunOnly  = new wxButton(this, idBtnRunOnly, _("Run Only"));
        m_BtnLoad     = new wxButton(this, idBtnLoadInput, _("Load input.txt"));
        m_BtnClear    = new wxButton(this, idBtnClear, _("Clear"));

        m_StatusBadge = new wxStaticText(this, wxID_ANY, _("READY  |  Press F6 to Build & Run test"));
        wxFont badgeFont = m_StatusBadge->GetFont();
        badgeFont.MakeBold();
        m_StatusBadge->SetFont(badgeFont);

        topBar->Add(m_BtnBuildRun, 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, 4);
        topBar->Add(m_BtnRunOnly, 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, 4);
        topBar->Add(m_BtnLoad, 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, 4);
        topBar->Add(m_BtnClear, 0, wxRIGHT | wxALIGN_CENTER_VERTICAL, 12);
        topBar->Add(m_StatusBadge, 1, wxALIGN_CENTER_VERTICAL);

        root->Add(topBar, 0, wxEXPAND | wxALL, 4);

        // 3 side-by-side panes: Input | Actual Output | Expected Output
        wxBoxSizer* ioRow = new wxBoxSizer(wxHORIZONTAL);

        wxFont mono(10, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);
        mono.SetFaceName("Consolas");

        auto makeCol = [&](const wxString& label, wxTextCtrl** outCtrl, bool readOnly) {
            wxBoxSizer* col = new wxBoxSizer(wxVERTICAL);
            wxStaticText* hdr = new wxStaticText(this, wxID_ANY, label);
            long style = wxTE_MULTILINE | wxTE_DONTWRAP | wxTE_RICH2;
            if (readOnly)
                style |= wxTE_READONLY;
            wxTextCtrl* ctrl = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, style);
            ctrl->SetFont(mono);
            *outCtrl = ctrl;
            col->Add(hdr, 0, wxBOTTOM, 2);
            col->Add(ctrl, 1, wxEXPAND);
            return col;
        };

        ioRow->Add(makeCol(_("Input (stdin)"), &m_InputCtrl, false), 1, wxEXPAND | wxRIGHT, 4);
        ioRow->Add(makeCol(_("Actual Output (stdout / stderr)"), &m_ActualCtrl, true), 1, wxEXPAND | wxRIGHT, 4);
        ioRow->Add(makeCol(_("Expected Output (optional)"), &m_ExpectedCtrl, false), 1, wxEXPAND);

        root->Add(ioRow, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 4);
        SetSizer(root);
    }

    void SetVerdict(const wxString& text, const wxColour& colour)
    {
        m_StatusBadge->SetForegroundColour(colour);
        m_StatusBadge->SetLabel(text);
        m_StatusBadge->Refresh();
        Layout();
    }

    void SetBusy(bool busy)
    {
        m_BtnBuildRun->Enable(!busy);
        m_BtnRunOnly->Enable(!busy);
    }

    wxTextCtrl* m_InputCtrl = nullptr;
    wxTextCtrl* m_ActualCtrl = nullptr;
    wxTextCtrl* m_ExpectedCtrl = nullptr;
    wxStaticText* m_StatusBadge = nullptr;
    wxButton* m_BtnBuildRun = nullptr;
    wxButton* m_BtnRunOnly = nullptr;
    wxButton* m_BtnLoad = nullptr;
    wxButton* m_BtnClear = nullptr;
};

class CpRunnerPlugin : public cbPlugin
{
public:
    CpRunnerPlugin()
        : m_Alive(std::make_shared<std::atomic<bool>>(true))
    {}

    ~CpRunnerPlugin() override
    {
        JoinWorkerAndStop();
    }

    void BuildMenu(wxMenuBar* menuBar) override
    {
        if (!IsAttached() || !menuBar)
            return;

        // View menu item to toggle CP Test Runner dock pane
        int viewIdx = menuBar->FindMenu(_("&View"));
        if (viewIdx != wxNOT_FOUND)
        {
            wxMenu* viewMenu = menuBar->GetMenu(viewIdx);
            wxMenuItemList& items = viewMenu->GetMenuItems();
            bool inserted = false;
            for (size_t i = 0; i < items.GetCount(); ++i)
            {
                if (items[i]->IsSeparator())
                {
                    viewMenu->InsertCheckItem(i, idMenuViewCpPane, _("&CP Test Runner\tAlt-Shift-T"),
                                              _("Show or hide the Competitive Programming Test Runner"));
                    inserted = true;
                    break;
                }
            }
            if (!inserted)
            {
                viewMenu->AppendCheckItem(idMenuViewCpPane, _("&CP Test Runner\tAlt-Shift-T"),
                                          _("Show or hide the Competitive Programming Test Runner"));
            }
        }

        // Build menu shortcut (F6)
        int buildIdx = menuBar->FindMenu(_("&Build"));
        if (buildIdx == wxNOT_FOUND)
            buildIdx = menuBar->FindMenu(_("&Tools"));
        if (buildIdx != wxNOT_FOUND)
        {
            wxMenu* buildMenu = menuBar->GetMenu(buildIdx);
            buildMenu->AppendSeparator();
            buildMenu->Append(idMenuRunCpTest, _("Run CP &Test\tF6"),
                              _("Build active target / file and run against CP Test Runner input"));
        }
    }

protected:
    void OnAttach() override
    {
        m_Alive->store(true);
        m_pPanel = new CpRunnerPanel(Manager::Get()->GetAppWindow());

        CodeBlocksDockEvent evt(cbEVT_ADD_DOCK_WINDOW);
        evt.name = "CpTestRunnerPane";
        evt.title = _("CP Test Runner");
        evt.pWindow = m_pPanel;
        evt.minimumSize.Set(320, 140);
        evt.desiredSize.Set(680, 220);
        evt.floatingSize.Set(760, 340);
        evt.dockSide = CodeBlocksDockEvent::dsBottom;
        evt.stretch = true;
        evt.shown = false;
        evt.hideable = true;
        Manager::Get()->ProcessEvent(evt);

        m_pPanel->m_BtnBuildRun->Bind(wxEVT_BUTTON, &CpRunnerPlugin::OnBtnBuildAndRun, this);
        m_pPanel->m_BtnRunOnly->Bind(wxEVT_BUTTON, &CpRunnerPlugin::OnBtnRunOnly, this);
        m_pPanel->m_BtnLoad->Bind(wxEVT_BUTTON, &CpRunnerPlugin::OnBtnLoadInput, this);
        m_pPanel->m_BtnClear->Bind(wxEVT_BUTTON, &CpRunnerPlugin::OnBtnClear, this);

        Manager::Get()->RegisterEventSink(
            cbEVT_COMPILER_FINISHED,
            new cbEventFunctor<CpRunnerPlugin, CodeBlocksEvent>(this, &CpRunnerPlugin::OnCompilerFinished));
    }

    void OnRelease(cb_unused bool appShutDown) override
    {
        m_Alive->store(false);
        m_PendingRunAfterBuild = false;
        JoinWorkerAndStop();

        Manager::Get()->RemoveAllEventSinksFor(this);

        if (m_pPanel)
        {
            CodeBlocksDockEvent evt(cbEVT_REMOVE_DOCK_WINDOW);
            evt.pWindow = m_pPanel;
            Manager::Get()->ProcessEvent(evt);
            m_pPanel->Destroy();
            m_pPanel = nullptr;
        }
    }

private:
    struct RunTargetInfo
    {
        bool ok = false;
        bool isProject = false;
        ProjectBuildTarget* target = nullptr;
        wxString exePath;
        wxString sourcePath;
        wxString workDir;
        wxString compilerExe;
        wxString errorMsg;
    };

    void JoinWorkerAndStop()
    {
        m_CancelFlag.store(true);
        if (m_Worker.joinable())
            m_Worker.join();
        m_CancelFlag.store(false);
    }

    void EnsurePaneShown()
    {
        if (!m_pPanel)
            return;
        if (!IsWindowReallyShown(m_pPanel))
        {
            CodeBlocksDockEvent evt(cbEVT_SHOW_DOCK_WINDOW);
            evt.pWindow = m_pPanel;
            Manager::Get()->ProcessEvent(evt);
        }
    }

    wxString ResolveGppForSingleFile(const wxString& compilerIdHint, bool isCFile)
    {
        Compiler* comp = nullptr;
        if (!compilerIdHint.empty())
            comp = CompilerFactory::GetCompiler(compilerIdHint);
        if (!comp)
            comp = CompilerFactory::GetDefaultCompiler();
        if (!comp)
            comp = CompilerFactory::GetCompiler("gcc");

        const wxString exeName = isCFile ? "gcc.exe" : "g++.exe";
        if (comp)
        {
            const wxString prog = isCFile ? comp->GetPrograms().C : comp->GetPrograms().CPP;
            if (!comp->GetMasterPath().empty() && !prog.empty())
            {
                wxString full = comp->GetMasterPath() + wxFileName::GetPathSeparator() + "bin" + wxFileName::GetPathSeparator() + prog;
                if (wxFileExists(full))
                    return full;
            }
            if (!comp->GetMasterPath().empty())
            {
                wxString full = comp->GetMasterPath() + wxFileName::GetPathSeparator() + "bin" + wxFileName::GetPathSeparator() + exeName;
                if (wxFileExists(full))
                    return full;
            }
        }
        return cbFindFileInPATH(exeName);
    }

    RunTargetInfo ResolveActiveTarget()
    {
        RunTargetInfo info;

        // Save modified active editor so we always compile current edits
        EditorManager* edMgr = Manager::Get()->GetEditorManager();
        cbEditor* activeEd = edMgr ? edMgr->GetBuiltinActiveEditor() : nullptr;
        if (activeEd && activeEd->GetModified())
            activeEd->Save();

        cbProject* prj = Manager::Get()->GetProjectManager()->GetActiveProject();
        if (prj)
        {
            info.isProject = true;
            wxString tgtName = prj->GetActiveBuildTarget();
            ProjectBuildTarget* bt = prj->GetBuildTarget(tgtName);
            if (!bt)
                bt = prj->GetBuildTarget(prj->GetDefaultExecuteTarget());
            if (!bt)
                bt = prj->GetBuildTarget(prj->GetFirstValidBuildTargetName(false));
            if (!bt && prj->GetBuildTargetsCount() > 0)
                bt = prj->GetBuildTarget(0);

            if (!bt)
            {
                info.errorMsg = _("Active project has no valid build target.");
                return info;
            }

            info.target = bt;
            wxString out = bt->GetOutputFilename();
            Manager::Get()->GetMacrosManager()->ReplaceMacros(out, bt);
            wxFileName outFn(out);
            if (outFn.IsRelative())
                outFn.MakeAbsolute(prj->GetBasePath());
            if (!outFn.HasExt())
                outFn.SetExt("exe");
            info.exePath = outFn.GetFullPath();

            wxString wdir = bt->GetWorkingDir();
            Manager::Get()->GetMacrosManager()->ReplaceMacros(wdir, bt);
            wxFileName wdFn(wdir);
            if (wdir.empty())
                info.workDir = prj->GetBasePath();
            else
            {
                if (wdFn.IsRelative())
                    wdFn.MakeAbsolute(prj->GetBasePath());
                info.workDir = wdFn.GetFullPath();
            }

            info.ok = true;
            return info;
        }

        if (activeEd && !activeEd->GetFilename().empty())
        {
            wxFileName srcFn(activeEd->GetFilename());
            wxString ext = srcFn.GetExt().Lower();
            bool isC = (ext == "c");
            wxFileName exeFn(srcFn);
            exeFn.SetExt("exe");

            info.isProject = false;
            info.sourcePath = srcFn.GetFullPath();
            info.exePath = exeFn.GetFullPath();
            info.workDir = srcFn.GetPath();
            info.compilerExe = ResolveGppForSingleFile(wxEmptyString, isC);
            info.ok = true;
            return info;
        }

        info.errorMsg = _("Open a project or C/C++ source file before running tests.");
        return info;
    }

    void StartExecution(bool buildFirst)
    {
        if (!m_pPanel || m_TestRunning)
            return;

        EnsurePaneShown();

        RunTargetInfo targetInfo = ResolveActiveTarget();
        if (!targetInfo.ok)
        {
            m_pPanel->SetVerdict(targetInfo.errorMsg, wxColour(190, 40, 40));
            return;
        }

        if (buildFirst && targetInfo.isProject)
        {
            cbCompilerPlugin* comp = Manager::Get()->GetPluginManager()->GetFirstCompiler();
            if (!comp)
            {
                m_pPanel->SetVerdict(_("Compiler plugin is not loaded."), wxColour(190, 40, 40));
                return;
            }
            if (comp->IsRunning())
            {
                m_pPanel->SetVerdict(_("Compiler is already busy..."), wxColour(180, 120, 0));
                return;
            }

            m_PendingRunAfterBuild = true;
            m_PendingExePath = targetInfo.exePath;
            m_PendingWorkDir = targetInfo.workDir;
            m_pPanel->SetBusy(true);
            m_pPanel->SetVerdict(_("COMPILING PROJECT..."), wxColour(30, 90, 180));

            int rc = comp->Build(targetInfo.target);
            if (!m_PendingRunAfterBuild)
            {
                // cbEVT_COMPILER_FINISHED already fired synchronously inside Build()
                return;
            }
            if (rc < 0)
            {
                m_PendingRunAfterBuild = false;
                m_pPanel->SetBusy(false);
                m_pPanel->SetVerdict(_("CE  |  Could not start project build"), wxColour(190, 40, 40));
                return;
            }
            if (!comp->IsRunning())
            {
                // Target was already up-to-date without spawning async commands
                m_PendingRunAfterBuild = false;
                LaunchWorker(m_PendingExePath, m_PendingWorkDir, wxEmptyString, wxEmptyString);
            }
            return;
        }

        if (targetInfo.isProject)
        {
            if (!wxFileExists(targetInfo.exePath))
            {
                m_pPanel->SetVerdict(_("Executable not built yet: ") + targetInfo.exePath, wxColour(190, 40, 40));
                return;
            }
            LaunchWorker(targetInfo.exePath, targetInfo.workDir, wxEmptyString, wxEmptyString);
            return;
        }

        // Single-file fallback
        bool needCompile = buildFirst || !wxFileExists(targetInfo.exePath);
        if (!needCompile && wxFileExists(targetInfo.sourcePath) && wxFileExists(targetInfo.exePath))
        {
            wxFileName sf(targetInfo.sourcePath), ef(targetInfo.exePath);
            if (sf.GetModificationTime() > ef.GetModificationTime())
                needCompile = true;
        }

        if (needCompile && targetInfo.compilerExe.empty())
        {
            m_pPanel->SetVerdict(_("CE  |  g++.exe not found (configure Compiler settings)"), wxColour(190, 40, 40));
            return;
        }

        LaunchWorker(targetInfo.exePath, targetInfo.workDir,
                     needCompile ? targetInfo.sourcePath : wxEmptyString,
                     needCompile ? targetInfo.compilerExe : wxEmptyString);
    }

    void OnCompilerFinished(CodeBlocksEvent& event)
    {
        event.Skip();
        if (!m_PendingRunAfterBuild || !m_pPanel)
            return;

        m_PendingRunAfterBuild = false;
        int exitCode = event.GetInt();
        if (exitCode != 0)
        {
            m_pPanel->SetBusy(false);
            m_pPanel->SetVerdict(wxString::Format(_("CE  |  Build failed (exit %d)"), exitCode),
                                 wxColour(190, 40, 40));
            return;
        }

        if (!wxFileExists(m_PendingExePath))
        {
            m_pPanel->SetBusy(false);
            m_pPanel->SetVerdict(_("CE  |  Output binary missing: ") + m_PendingExePath,
                                 wxColour(190, 40, 40));
            return;
        }

        LaunchWorker(m_PendingExePath, m_PendingWorkDir, wxEmptyString, wxEmptyString);
    }

    void LaunchWorker(const wxString& exePath,
                      const wxString& workDir,
                      const wxString& singleSrcPath,
                      const wxString& compilerExe)
    {
        if (!m_pPanel)
            return;

        JoinWorkerAndStop();

        m_TestRunning = true;
        m_pPanel->SetBusy(true);
        m_pPanel->SetVerdict(singleSrcPath.empty() ? _("RUNNING TEST...") : _("COMPILING & RUNNING..."),
                             wxColour(30, 90, 180));

        const std::wstring wExe  = exePath.ToStdWstring();
        const std::wstring wCwd  = workDir.ToStdWstring();
        const std::wstring wSrc  = singleSrcPath.ToStdWstring();
        const std::wstring wGpp  = compilerExe.ToStdWstring();

        const wxString rawIn = m_pPanel->m_InputCtrl->GetValue();
        const wxCharBuffer inBuf = rawIn.ToUTF8();
        const std::string stdinUtf8(inBuf ? inBuf.data() : "");
        const wxString expectedRaw = m_pPanel->m_ExpectedCtrl->GetValue();

        std::weak_ptr<std::atomic<bool>> weakAlive = m_Alive;

        m_Worker = std::thread([this, weakAlive, wExe, wCwd, wSrc, wGpp, stdinUtf8, expectedRaw]() {
            if (!wSrc.empty() && !wGpp.empty())
            {
                std::wstring stdFlag = L"-std=gnu++20";
                if (wSrc.size() >= 2 && (wSrc.substr(wSrc.size() - 2) == L".c" || wSrc.substr(wSrc.size() - 2) == L".C"))
                    stdFlag = L"-std=gnu17";
                std::wstring compCmd = QuoteWideArg(wGpp) + L" -O2 " + stdFlag + L" " + QuoteWideArg(wSrc) + L" -o " + QuoteWideArg(wExe);
                std::atomic<bool> noCancel{false};
                ProcessRunResult cres = ExecuteWinProcess(wGpp, compCmd, wCwd, "", 30000, noCancel);
                if (!cres.started || cres.exitCode != 0)
                {
                    if (auto alive = weakAlive.lock(); alive && alive->load())
                    {
                        CallAfter([this, weakAlive, cres]() {
                            if (auto a = weakAlive.lock(); a && a->load() && m_pPanel)
                            {
                                m_TestRunning = false;
                                m_pPanel->SetBusy(false);
                                wxString errText = BytesToWx(cres.stdErr);
                                if (errText.empty()) errText = BytesToWx(cres.stdOut);
                                if (!cres.started)
                                    errText = wxString::Format(_("Failed to invoke compiler (Win32 error %lu)"), cres.win32Error);
                                m_pPanel->m_ActualCtrl->SetValue(errText);
                                m_pPanel->SetVerdict(wxString::Format(_("CE  |  Single-file build failed (exit %lu)"), cres.exitCode),
                                                     wxColour(190, 40, 40));
                            }
                        });
                    }
                    return;
                }
            }

            ProcessRunResult r = ExecuteWinProcess(wExe, QuoteWideArg(wExe), wCwd, stdinUtf8, kDefaultTimeLimitMs, m_CancelFlag);

            if (auto alive = weakAlive.lock(); alive && alive->load())
            {
                CallAfter([this, weakAlive, r, expectedRaw]() {
                    if (auto a = weakAlive.lock(); a && a->load() && m_pPanel)
                    {
                        m_TestRunning = false;
                        m_pPanel->SetBusy(false);

                        wxString actualOut = BytesToWx(r.stdOut);
                        wxString errOut = BytesToWx(r.stdErr);
                        wxString display = actualOut;
                        if (!errOut.empty())
                        {
                            if (!display.empty() && !display.EndsWith("\n"))
                                display += "\n";
                            display += "--- stderr ---\n" + errOut;
                        }
                        m_pPanel->m_ActualCtrl->SetValue(display);

                        if (r.cancelled)
                        {
                            m_pPanel->SetVerdict(_("CANCELLED"), wxColour(120, 120, 120));
                            return;
                        }
                        if (!r.started)
                        {
                            m_pPanel->SetVerdict(wxString::Format(_("ERR  |  Launch failed (Win32 %lu)"), r.win32Error),
                                                 wxColour(190, 40, 40));
                            return;
                        }

                        const wxString metrics = wxString::Format(_("%.1f ms  |  %.2f MB Peak RAM"), r.elapsedMs, r.peakMemoryMB);
                        if (r.timedOut)
                        {
                            m_pPanel->SetVerdict(wxString::Format(_("TLE (>%.1f s)  |  %s"),
                                                                  kDefaultTimeLimitMs / 1000.0, metrics),
                                                 wxColour(200, 100, 0));
                        }
                        else if (r.exitCode != 0)
                        {
                            m_pPanel->SetVerdict(wxString::Format(_("RE (exit %ld)  |  %s"),
                                                                  static_cast<long>(r.exitCode), metrics),
                                                 wxColour(190, 40, 40));
                        }
                        else
                        {
                            wxString normExp = NormalizeForCompare(expectedRaw);
                            if (normExp.empty())
                            {
                                m_pPanel->SetVerdict(wxString::Format(_("OK (exit 0)  |  %s"), metrics),
                                                     wxColour(20, 130, 50));
                            }
                            else
                            {
                                wxString normAct = NormalizeForCompare(actualOut);
                                if (normAct == normExp)
                                    m_pPanel->SetVerdict(wxString::Format(_("AC  |  %s"), metrics),
                                                         wxColour(20, 140, 50));
                                else
                                    m_pPanel->SetVerdict(wxString::Format(_("WA  |  %s"), metrics),
                                                         wxColour(190, 40, 40));
                            }
                        }
                    }
                });
            }
        });
    }

    void OnMenuRunTest(wxCommandEvent&) { StartExecution(true); }
    void OnBtnBuildAndRun(wxCommandEvent&) { StartExecution(true); }
    void OnBtnRunOnly(wxCommandEvent&) { StartExecution(false); }

    void OnToggleViewPane(wxCommandEvent&)
    {
        if (!m_pPanel)
            return;
        CodeBlocksDockEvent evt(IsWindowReallyShown(m_pPanel) ? cbEVT_HIDE_DOCK_WINDOW : cbEVT_SHOW_DOCK_WINDOW);
        evt.pWindow = m_pPanel;
        Manager::Get()->ProcessEvent(evt);
    }

    void OnUpdateViewPaneUI(wxUpdateUIEvent& event)
    {
        event.Check(m_pPanel && IsWindowReallyShown(m_pPanel));
    }

    void OnBtnLoadInput(wxCommandEvent&)
    {
        if (!m_pPanel)
            return;

        wxArrayString candidates;
        if (cbEditor* ed = Manager::Get()->GetEditorManager()->GetBuiltinActiveEditor())
        {
            wxFileName fn(ed->GetFilename());
            if (!fn.GetPath().empty())
                candidates.Add(fn.GetPath());
        }
        if (cbProject* prj = Manager::Get()->GetProjectManager()->GetActiveProject())
        {
            if (!prj->GetBasePath().empty())
                candidates.Add(prj->GetBasePath());
        }

        wxString chosenIn;
        for (const wxString& dir : candidates)
        {
            wxFileName p(dir, "input.txt");
            if (wxFileExists(p.GetFullPath()))
            {
                chosenIn = p.GetFullPath();
                break;
            }
        }

        if (chosenIn.empty())
        {
            wxFileDialog dlg(m_pPanel, _("Select test input file"),
                             candidates.empty() ? wxEmptyString : candidates[0],
                             wxEmptyString, _("Text files (*.txt;*.in)|*.txt;*.in|All files (*.*)|*.*"),
                             wxFD_OPEN | wxFD_FILE_MUST_EXIST);
            if (dlg.ShowModal() != wxID_OK)
                return;
            chosenIn = dlg.GetPath();
        }

        wxFile f;
        if (f.Open(chosenIn))
        {
            m_pPanel->m_InputCtrl->SetValue(cbReadFileContents(f, wxFONTENCODING_UTF8));
        }

        // Auto-load matching expected output if present alongside input.txt
        wxString baseDir = wxFileName(chosenIn).GetPath();
        for (const wxString& expName : { wxString("output.txt"), wxString("expected.txt"), wxString("ans.txt") })
        {
            wxFileName expFn(baseDir, expName);
            if (wxFileExists(expFn.GetFullPath()))
            {
                wxFile ef;
                if (ef.Open(expFn.GetFullPath()))
                {
                    m_pPanel->m_ExpectedCtrl->SetValue(cbReadFileContents(ef, wxFONTENCODING_UTF8));
                    break;
                }
            }
        }
        m_pPanel->SetVerdict(_("Loaded ") + wxFileName(chosenIn).GetFullName(), wxColour(40, 90, 160));
    }

    void OnBtnClear(wxCommandEvent&)
    {
        if (!m_pPanel)
            return;
        m_pPanel->m_InputCtrl->Clear();
        m_pPanel->m_ActualCtrl->Clear();
        m_pPanel->m_ExpectedCtrl->Clear();
        m_pPanel->SetVerdict(_("READY  |  Press F6 to Build & Run test"), wxColour(60, 60, 60));
    }

    CpRunnerPanel* m_pPanel = nullptr;
    std::shared_ptr<std::atomic<bool>> m_Alive;
    std::atomic<bool> m_CancelFlag{false};
    std::thread m_Worker;
    bool m_TestRunning = false;
    bool m_PendingRunAfterBuild = false;
    wxString m_PendingExePath;
    wxString m_PendingWorkDir;

    DECLARE_EVENT_TABLE()
};

BEGIN_EVENT_TABLE(CpRunnerPlugin, cbPlugin)
    EVT_MENU(idMenuRunCpTest, CpRunnerPlugin::OnMenuRunTest)
    EVT_MENU(idMenuViewCpPane, CpRunnerPlugin::OnToggleViewPane)
    EVT_UPDATE_UI(idMenuViewCpPane, CpRunnerPlugin::OnUpdateViewPaneUI)
END_EVENT_TABLE()

namespace
{
    PluginRegistrant<CpRunnerPlugin> reg(_T("CpRunnerPlugin"));
}
