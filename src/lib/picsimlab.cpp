/* ########################################################################

   PICSimLab - Programmable IC Simulator Laboratory

   ########################################################################

   Copyright (c) : 2010-2027  Luis Claudio Gambôa Lopes <lcgamboa@yahoo.com>

   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2, or (at your option)
   any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software
   Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

   For e-mail suggestions :  lcgamboa@yahoo.com
   ######################################################################## */

#include "picsimlab.h"
#include "oscilloscope.h"
#include "spareparts.h"

#include <unistd.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "rcontrol.h"

#include "time.h"

#ifdef _USE_PICSTARTP_
extern char PROGDEVICE[100];
#endif
char SERIALDEVICE[100];

CPICSimLab PICSimLab;

CPICSimLab::CPICSimLab() {
    start_time = std::chrono::steady_clock::now();
    JUMPSTEPS = DEFAULTJS;
    NSTEP = NSTEPKT;
    NSTEPJ = NSTEP / JUMPSTEPS;
    pboard = NULL;
    mcurun = 1;
    mcupwr = 1;
    mcurst = 0;
    mcudbg = 0;
    cpustate = CPU_RUNNING;
    debug_port = 1234;
    remotec_port = 5000;
    HOME = "";
    FNAME = " ";
    OldPath = "";
    PATH = "";
    Instance = 0;
    debug_type = 0;
    debug = 0;
    Errors.clear();
    NeedReboot = 0;
    lab = DEFAULT_BOARD;
    lab_ = DEFAULT_BOARD;
    Workspacefn = "";
    LastWorkspacefn = "";
    status = 0;
    scale = 1.0;
    need_resize = 0;
    tgo = 0;
    plWidth = 10;
    plHeight = 10;
    use_dsr_reset = 1;
    settodestroy = 0;
    sync = 0;
    SHARE = "";
    pzwtmpdir[0] = 0;
    lastpzwtmpdir[0] = 0;
    check_for_devel = 0;
    pw_vscode_path = " ";
    pw_mplabx_path = " ";
    pzw_creation_date = " ";

    OnUpdateStatus = NULL;
    OnConfigure = NULL;
    OnClockSet = NULL;
    OnReadPreferences = NULL;
    OnSavePrefs = NULL;
    OnLoadHexFile = NULL;
    OnOpenLoadHexFileDialog = NULL;
    OnEndSimulation = NULL;
    OnUpdateGUI = NULL;
    OnConfigMenuGUI = NULL;
    OnCanvasCmd = NULL;
    OnWindowCmd = NULL;
}

void CPICSimLab::Init(void) {
    // check for other instances
    StartRControl();
}
/*
#ifdef _WIN_
void usleep(unsigned int usec) {
    HANDLE timer;
    LARGE_INTEGER ft;

    ft.QuadPart = -(10 * (__int64)usec);

    timer = CreateWaitableTimer(NULL, TRUE, NULL);
    SetWaitableTimer(timer, &ft, 0, NULL, NULL, 0);
    WaitForSingleObject(timer, INFINITE);
    CloseHandle(timer);
}
#endif
*/

void CPICSimLab::SetJUMPSTEPS(int js) {
    JUMPSTEPS = js;
    if (JUMPSTEPS) {
        NSTEPJ = NSTEP / JUMPSTEPS;
    } else {
        NSTEPJ = NSTEP;
    }
}

void CPICSimLab::DeleteBoard(void) {
    if (pboard) {
        delete pboard;
        pboard = NULL;
    }
    mcurun = 1;
    mcupwr = 1;
    mcurst = 0;
}

void CPICSimLab::SetCpuState(const PICSimlabCPUState cs) {
    cpustate = cs;
}

void CPICSimLab::StartRControl(void) {
    char fname[1024];

    int lc;
    int ivalue;

    std::string name;
    std::string value;

    mcurun = 1;
    mcupwr = 1;
    mcurst = 0;

    snprintf(fname, sizeof(fname), "%s/picsimlab.ini", (const char*)HOME.c_str());

    prefs.clear();
    if (SystemCmd(PSC_FILEEXISTS, fname)) {
        if (LoadFromFile(prefs, fname)) {
            for (lc = 0; lc < (int)prefs.size(); lc++) {
                if (!SplitPrefsLine(prefs.at(lc), name, value)) {
                    continue;
                }

                if (name == "picsimlab_remotecp") {
                    if (ParseIntPref(value, ivalue) && (ivalue > 0) && (ivalue <= (65535 - 100))) {
                        remotec_port = ivalue;
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid picsimlab_remotecp \"%s\", using %hu\n",
                               PICSimLab.GetElapsedSeconds(), value.c_str(), remotec_port);
                    }
                }

                if (name == "picsimlab_debugp") {
                    if (ParseIntPref(value, ivalue) && (ivalue > 0) && (ivalue <= (65535 - 100))) {
                        debug_port = ivalue;
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid picsimlab_debugp \"%s\", using %hu\n",
                               PICSimLab.GetElapsedSeconds(), value.c_str(), debug_port);
                    }
                }
            }
        }
    }

#ifndef __EMSCRIPTEN__

    while (rcontrol_init(remotec_port + Instance)) {
        Instance++;
        if (Instance > 100) {
            printf("[%10.3f] PICSimLab: Instance error\n", PICSimLab.GetElapsedSeconds());
            exit(-1);
        }
    }
#endif
}

void CPICSimLab::Set_mcudbg(int pd) {
    mcudbg = pd;

    if (mcudbg) {
        JUMPSTEPS = 0;
        NSTEPJ = NSTEP;
    } else {
        JUMPSTEPS = DEFAULTJS;
        NSTEPJ = (JUMPSTEPS) ? (NSTEP / JUMPSTEPS) : NSTEP;
    }
}

void CPICSimLab::SetDebugPort(unsigned short dp) {
    debug_port = dp;
}

void CPICSimLab::SetRemotecPort(unsigned short rcp) {
    remotec_port = rcp;
#ifndef __EMSCRIPTEN__
    rcontrol_end();
    rcontrol_init(remotec_port);
#endif
}

int CPICSimLab::GetDebugStatus(void) {
    return debug;
}

void CPICSimLab::SetDebugStatus(int dbs) {
    debug = (dbs != 0) ? 1 : 0;
}

void CPICSimLab::UpdateStatus(const PICSimlabStatus field, const std::string msg) {
    if ((OnUpdateStatus) && (field < PS_LAST)) {
        (*OnUpdateStatus)(field, msg);
    }
}

void CPICSimLab::ConfigMenuGUI(const PICSimlabGUIMenu type) {
    if (OnConfigMenuGUI) {
        (*OnConfigMenuGUI)(type);
    }
}

int CPICSimLab::CanvasCmd(const CanvasCmd_t cmd) {
    if (PICSimLab.OnCanvasCmd) {
        return (*PICSimLab.OnCanvasCmd)(cmd);
    }
    return -1;
}

void CPICSimLab::SetClock(const float clk, const int update) {
    if ((!std::isfinite(clk)) || (clk < 0.001f) || (clk > 1000.0f)) {
        printf("[%10.3f] PICSimLab: Invalid clock value %f ignored!\n", PICSimLab.GetElapsedSeconds(), clk);
        return;
    }

    if ((OnClockSet)) {
        (*OnClockSet)(clk, update);
    }
    NSTEP = (int)(clk * NSTEPKT);
    NSTEPJ = (JUMPSTEPS) ? (NSTEP / JUMPSTEPS) : NSTEP;
    if (pboard) {
        pboard->MSetFreq(NSTEP * NSTEPKF);
    }
}

float CPICSimLab::GetClock(void) {
    return pboard->MGetFreq() / 1000000.0;
}

void CPICSimLab::SavePrefs(std::string name, std::string value) {
    std::string pname;
    std::string pvalue;

    for (int lc = 0; lc < (int)prefs.size(); lc++) {
        if (!SplitPrefsLine(prefs.at(lc), pname, pvalue)) {
            continue;
        }

        if (pname == name) {
            prefs[lc] = name + "\t= \"" + value + "\"";

            return;
        }
    }
    prefs.push_back(name + "\t= \"" + value + "\"");
}

void CPICSimLab::OpenLoadHexFileDialog(void) {
    if (OnOpenLoadHexFileDialog) {
        (*OnOpenLoadHexFileDialog)();
    }
}

void CPICSimLab::SetNeedReboot(int nr) {
#ifndef __EMSCRIPTEN__
    NeedReboot = nr;
#endif
}

void CPICSimLab::RegisterError(const std::string module, const std::string error) {
    printf("[%10.3f] #Error# %s: %s\n", PICSimLab.GetElapsedSeconds(), module.c_str(), error.c_str());
    Errors.push_back(error);
}

std::string CPICSimLab::GetAppImagePath(void) {
    if (!(strcmp(_PKG_, "Appimage") == 0)) {
        return "";
    }

    const char* appimage = getenv("APPIMAGE");
    if (appimage && appimage[0]) {
        return appimage;
    }

    const char* argv0 = getenv("ARGV0");
    if (argv0 && argv0[0]) {
        if (argv0[0] == '/') {
            return argv0;
        } else {
            const char* owd = getenv("OWD");
            if (owd && owd[0]) {
                return std::string(owd) + "/" + argv0;
            }
            char cwd[4096];
            if (getcwd(cwd, sizeof(cwd))) {
                return std::string(cwd) + "/" + argv0;
            }
        }
    }

    return "";
}

void CPICSimLab::EndSimulation(int saveold, const char* newpath) {
    char home[1024];
    char fname[1280];

#ifndef __EMSCRIPTEN__
    if (Workspacefn.length() > 0) {
        switch (saveold) {
            case 0:
                SaveWorkspace(Workspacefn);
                Workspacefn = "";
                break;
            case 1: {
                const int labt = lab;
                lab = lab_;
                SaveWorkspace(Workspacefn);
                lab = labt;
                Workspacefn = "";
                break;
            }
            default:
                break;
        }
    }
#endif

    SetSimulationRun(1);

#ifndef __EMSCRIPTEN__
    rcontrol_end();
#endif

    if (OnEndSimulation) {
        (*OnEndSimulation)();
    }

    // write options
    SystemCmd(PSC_GETUSERDATADIR, "picsimlab", home);

    SystemCmd(PSC_CREATEDIR, home);

    if (Instance) {
        snprintf(fname, sizeof(fname), "%s/picsimlab_%i.ini", home, Instance);
    } else {
        snprintf(fname, sizeof(fname), "%s/picsimlab.ini", home);
    }

    SavePrefs("picsimlab_version", _VERSION_);
    SavePrefs("picsimlab_lab", boards_list[lab].name_);
    SavePrefs("picsimlab_debug", std::to_string(GetDebugStatus()));
    SavePrefs("picsimlab_debugt", std::to_string(GetDebugType()));
    SavePrefs("picsimlab_debugp", std::to_string(GetDebugPort()));
    SavePrefs("picsimlab_c_dev", std::to_string(GetCheckForDevelVersionUpdate()));
    SavePrefs("picsimlab_remotecp", std::to_string(GetRemotecPort()));
    if (OnSavePrefs) {
        (*OnSavePrefs)();
    }
    SavePrefs("picsimlab_scale", std::to_string(scale));
    SavePrefs("picsimlab_dsr_reset", std::to_string(GetUseDSRReset()));
    SavePrefs("osc_on", std::to_string(pboard->GetUseOscilloscope()));
    SavePrefs("spare_on", std::to_string(pboard->GetUseSpareParts()));
#ifndef _WIN_
    SavePrefs("picsimlab_lser", SERIALDEVICE);
#ifdef _USE_PICSTARTP_
    SavePrefs("picsimlab_lprog", PROGDEVICE);
#endif
#else
    SavePrefs("picsimlab_wser", SERIALDEVICE);
#ifdef _USE_PICSTARTP_
    SavePrefs("picsimlab_wprog", PROGDEVICE);
#endif
#endif

    if (PATH.size() > 0) {
        SavePrefs("picsimlab_lpath", PATH);
    } else {
        SavePrefs("picsimlab_lpath", " ");
    }
    SavePrefs("picsimlab_lfile", FNAME);

    SavePrefs("picsimlab_pw_vscodep", pw_vscode_path);
    SavePrefs("picsimlab_pw_mplabxp", pw_mplabx_path);

    if ((Workspacefn.length() > 0) && GetNeedReboot() && (saveold == 2)) {
        SavePrefs("picsimlab_lwsfn", Workspacefn);
    } else {
        SavePrefs("picsimlab_lwsfn", " ");
    }

    if ((strlen(pzwtmpdir) > 0) && GetNeedReboot() && (saveold == 2)) {
        SavePrefs("picsimlab_ltmpdir", pzwtmpdir);
    } else {
        SavePrefs("picsimlab_ltmpdir", " ");
    }

    pboard->WritePreferences();

    Oscilloscope.WritePreferences();
    SpareParts.WritePreferences();

    PrefsSaveToFile(fname);

    // write memory
    if (Instance) {
        snprintf(fname, sizeof(fname), "%s/mdump_%s_%s_%i.hex", home, boards_list[lab_].name_,
                 (const char*)proc_.c_str(), Instance);
    } else {
        snprintf(fname, sizeof(fname), "%s/mdump_%s_%s.hex", home, boards_list[lab_].name_, (const char*)proc_.c_str());
    }
    printf("[%10.3f] PICSimLab: Saving \"%s\"\n", PICSimLab.GetElapsedSeconds(), fname);
    pboard->MDumpMemory(fname);

    pboard->MEnd();

    if (Instance) {
        snprintf(fname, sizeof(fname), "%s/parts_%s_%i.pcf", home, boards_list[lab_].name_, Instance);
    } else {
        snprintf(fname, sizeof(fname), "%s/parts_%s.pcf", home, boards_list[lab_].name_);
    }
    if (SpareParts.GetLoadConfigFile().length() == 0) {  // Save only if spare parts window is created
        SpareParts.SaveConfig(fname);
        SpareParts.DeleteParts();
    }
    if (Instance) {
        snprintf(fname, sizeof(fname), "%s/palias_%s_%i.ppa", home, boards_list[lab_].name_, Instance);
    } else {
        snprintf(fname, sizeof(fname), "%s/palias_%s.ppa", home, boards_list[lab_].name_);
    }
    SpareParts.SavePinAlias(fname);

    scale = 1.0;

    if (GetNeedReboot()) {
        std::string cmd;
        char* ptr = NULL;
        const std::string appimage = GetAppImagePath();
        const char* appdir = getenv("APPDIR");
        int internal_path = 0;

        printf("[%10.3f] PICSimLab: Reboot !!!\n", PICSimLab.GetElapsedSeconds());
        rcontrol_server_end();
        DeleteBoard();

        if (!appimage.empty()) {
            cmd = "\"" + appimage + "\"";
        } else {
            char exe[4096];
            SystemCmd(PSC_GETEXECUTABLEPATH, NULL, exe);
            cmd = "\"" + std::string(exe) + "\"";
        }

        if (!appimage.empty() && appdir && newpath && (newpath[0] == '/')) {
            const size_t appdir_len = strlen(appdir);
            internal_path =
                (!strncmp(newpath, appdir, appdir_len) && ((newpath[appdir_len] == '/') || (newpath[appdir_len] == 0)));
        }

        if (newpath && !internal_path) {
            if (strstr(newpath, ".pzw")) {
                cmd += " \"";
                cmd += newpath;
                cmd += "\"";
            } else {
                cmd += " ";
                cmd += newpath;
            }
            ptr = strstr((char*)newpath, "picsimlab_workspace");
        } else if (internal_path) {
            printf("[%10.3f] PICSimLab: Ignoring AppImage internal path on restart: %s\n",
                   PICSimLab.GetElapsedSeconds(), newpath);
        }
        printf("[%10.3f] PICSimLab: Run cmd: %s\n", PICSimLab.GetElapsedSeconds(), cmd.c_str());

        if (strlen(pzwtmpdir) && !ptr && (saveold != 2)) {
            SystemCmd(PSC_REMOVEDIR, pzwtmpdir);
        }

        printf("[%10.3f] PICSimLab: End Board Simulation.\n", PICSimLab.GetElapsedSeconds());
#if !defined(__EMSCRIPTEN__) && !defined(_CONSOLE_LOG_)
        fflush(stdout);
        freopen_UTF8(NULLFILE, "w", stdout);
        fflush(stderr);
        freopen_UTF8(NULLFILE, "w", stderr);
        char fnamel[1200];
        snprintf(fnamel, 1199, "%s/picsimlab_log%i.txt", (const char*)HOME.c_str(), Instance);
        FILE* flog;
        flog = fopen_UTF8(fnamel, "a");
        if (flog) {
            fprintf(flog, "PICSimLab: Finish Ok\n");
            fclose(flog);
        }
#else
        printf("PICSimLab: Finish Ok\n");
        fflush(stdout);
#endif
        SystemCmd(PSC_EXECUTE, cmd.c_str());
        exit(0);
    } else {
        printf("[%10.3f] PICSimLab: End Board Simulation.\n", PICSimLab.GetElapsedSeconds());
    }

    Oscilloscope.WindowCmd(PW_MAIN, NULL, PWA_WINDOWHIDE, NULL);
    SpareParts.WindowCmd(PW_MAIN, NULL, PWA_WINDOWHIDE, NULL);

    DeleteBoard();
}

// legacy format support before 0.8.2
static const char old_board_names[6][20] = {"Breadboard", "McLab1", "K16F", "McLab2", "PICGenios", "Arduino_Uno"};

int CPICSimLab::LoadWorkspace(std::string fnpzw, const int show_readme, const int save_old) {
    char home[1024];
    char fzip[1280];

    if (!SystemCmd(PSC_FILEEXISTS, fnpzw.c_str())) {
        RegisterError("PICSimLab", "File " + fnpzw + " not found!");
        return 1;
    }

    if (fnpzw.find(".pzw") == std::string::npos) {
        RegisterError("PICSimLab", "File " + fnpzw + " is not a .pzw file!");
        return 2;
    }
    // write options

    if (strlen(pzwtmpdir)) {
        SystemCmd(PSC_REMOVEDIR, pzwtmpdir);
    }

    char btdir[256];
    SystemCmd(PSC_GETTEMPDIR, "PICSimLab", btdir);
    snprintf(pzwtmpdir, 1023, "%s/picsimlab-XXXXXX", btdir);
    close(mkstemp(pzwtmpdir));
    unlink(pzwtmpdir);
    SystemCmd(PSC_CREATEDIR, pzwtmpdir);

    memcpy(fzip, pzwtmpdir, 1023);
    strncat(fzip, "/", 1023);

    memcpy(home, pzwtmpdir, 1023);
    strncat(home, "/picsimlab_workspace", 1023);

    SystemCmd(PSC_UNZIPDIR, fnpzw.c_str(), fzip);

    EndSimulation(save_old, fnpzw.c_str());

    SetWorkspaceFileName(fnpzw);

    snprintf(fzip, 1279, "%s/picsimlab.ini", home);
    std::vector<std::string> prefsw;
    prefsw.clear();
    int lc;
    char* value;
    char* name;
    char* saveptr = NULL;
#ifdef LEGACY081
    char name_[100];
    char value_[400];
    int llab = 0;
#endif

    char line[1024];
    if (LoadFromFile(prefsw, fzip)) {
        for (lc = 0; lc < (int)prefsw.size(); lc++) {
            snprintf(line, sizeof(line), "%s", prefsw.at(lc).c_str());
            name = strtok_r(line, "\t= ", &saveptr);
            strtok_r(NULL, " ", &saveptr);
            value = strtok_r(NULL, "\"", &saveptr);
            if ((name == NULL) || (value == NULL))
                continue;

            if (!strcmp(name, "picsimlab_version")) {
                int maj, min, rev, ser;
                int maj_, min_, rev_, ser_;

                pzw_ver = value;

                sscanf(_VERSION_, "%i.%i.%i", &maj, &min, &rev);
                ser = maj * 10000 + min * 100 + rev;

                sscanf(value, "%i.%i.%i", &maj_, &min_, &rev_);
                ser_ = maj_ * 10000 + min_ * 100 + rev_;

                if (ser_ > ser) {
                    RegisterError("PicsimLab", "The loaded workspace was made with a newer version " + pzw_ver +
                                                   ".\n Please update your PICSimLab " _VERSION_ " .");
                }

                continue;
            }
            if (!strcmp(name, "pzw_creation_date")) {
                pzw_creation_date = value;
                continue;
            }
            if (!strcmp(name, "pzw_modify_date")) {
                continue;
            }
#ifndef LEGACY081
            SavePrefs(name, value);
#else
            snprintf(name_, sizeof(name_), "%s", name);
            snprintf(value_, sizeof(value_), "%s", value);

            // legacy mode compatibility
            if (!strcmp(name_, "lab")) {
                char oldname[1500];

                strcpy(name_, "picsimlab_lab");
                sscanf(value_, "%i", &llab);

                if (llab < 0 || llab >= (int)(sizeof(old_board_names) / sizeof(old_board_names[0]))) {
                    llab = 0;
                    continue;  // not a legacy board index
                }

                strcpy(value_, old_board_names[llab]);

                snprintf(oldname, 1499, "%sparts_%02i.pcf", home, llab);

                if (SystemCmd(PSC_FILEEXISTS, oldname)) {
                    char newname[1500];
                    snprintf(newname, 1499, "%sparts_%s.pcf", home, old_board_names[llab]);
                    SystemCmd(PSC_RENAMEFILE, oldname, newname);
                }
            }
            if (!strcmp(name_, "debug")) {
                strcpy(name_, "picsimlab_debug");
            }
            if (!strcmp(name_, "position")) {
                strcpy(name_, "picsimlab_position");
            }
            if (!strcmp(name_, "lfile")) {
                strcpy(name_, "picsimlab_lfile");
            }
            if (!strcmp(name_, "clock")) {
                snprintf(name_, sizeof(name_), "%s_clock", old_board_names[llab]);
            }
            if (!strcmp(name_, "p0_proc")) {
                snprintf(name_, sizeof(name_), "%s_proc", old_board_names[0]);

                char oldname[1500];
                char newname[1500];
                snprintf(oldname, 1499, "%smdump_00_%s.hex", home, value);
                snprintf(newname, 1499, "%smdump_%s_%s.hex", home, old_board_names[0], value);
                SystemCmd(PSC_RENAMEFILE, oldname, newname);
            }
            if (!strcmp(name_, "p1_proc")) {
                snprintf(name_, sizeof(name_), "%s_proc", old_board_names[1]);

                char oldname[1500];
                char newname[1500];
                snprintf(oldname, 1499, "%smdump_01_%s.hex", home, value);
                snprintf(newname, 1499, "%smdump_%s_%s.hex", home, old_board_names[1], value);
                SystemCmd(PSC_RENAMEFILE, oldname, newname);
            }
            if (!strcmp(name_, "p2_proc")) {
                snprintf(name_, sizeof(name_), "%s_proc", old_board_names[2]);

                char oldname[1500];
                char newname[1500];
                snprintf(oldname, 1499, "%smdump_02_%s.hex", home, value);
                snprintf(newname, 1499, "%smdump_%s_%s.hex", home, old_board_names[2], value);
                SystemCmd(PSC_RENAMEFILE, oldname, newname);
            }
            if (!strcmp(name_, "p3_proc")) {
                snprintf(name_, sizeof(name_), "%s_proc", old_board_names[3]);

                char oldname[1500];
                char newname[1500];
                snprintf(oldname, 1499, "%smdump_03_%s.hex", home, value);
                snprintf(newname, 1499, "%smdump_%s_%s.hex", home, old_board_names[3], value);
                SystemCmd(PSC_RENAMEFILE, oldname, newname);
            }
            if (!strcmp(name_, "p4_proc")) {
                snprintf(name_, sizeof(name_), "%s_proc", old_board_names[4]);

                char oldname[1500];
                char newname[1500];
                snprintf(oldname, 1499, "%smdump_04_%s.hex", home, value);
                snprintf(newname, 1499, "%smdump_%s_%s.hex", home, old_board_names[4], value);
                SystemCmd(PSC_RENAMEFILE, oldname, newname);
            }
            if (!strcmp(name_, "p5_proc")) {
                snprintf(name_, sizeof(name_), "%s_proc", old_board_names[5]);

                char oldname[1500];
                char newname[1500];
                snprintf(oldname, 1499, "%smdump_05_%s.hex", home, value);
                snprintf(newname, 1499, "%smdump_%s_%s.hex", home, old_board_names[5], value);
                SystemCmd(PSC_RENAMEFILE, oldname, newname);
            }

            char* ptr;
            if ((ptr = strstr(name, "p0_"))) {
                snprintf(name_, sizeof(name_), "%s_%s", old_board_names[0], ptr + 3);
            }
            if ((ptr = strstr(name, "p1_"))) {
                snprintf(name_, sizeof(name_), "%s_%s", old_board_names[1], ptr + 3);
            }
            if ((ptr = strstr(name, "p2_"))) {
                snprintf(name_, sizeof(name_), "%s_%s", old_board_names[2], ptr + 3);
            }
            if ((ptr = strstr(name, "p3_"))) {
                snprintf(name_, sizeof(name_), "%s_%s", old_board_names[3], ptr + 3);
            }
            if ((ptr = strstr(name, "p4_"))) {
                snprintf(name_, sizeof(name_), "%s_%s", old_board_names[4], ptr + 3);
            }
            if ((ptr = strstr(name, "p5_"))) {
                snprintf(name_, sizeof(name_), "%s_%s", old_board_names[5], ptr + 3);
            }

            SavePrefs(name_, value_);
#endif
        }
    }
    PrefsSaveToFile(fzip);

    // Configure(home, 0, 0, NULL, 1);
    Configure(home);

    need_resize = 1;

    char code_src[512];
    snprintf(code_src, sizeof(code_src), "%s", pboard->GetPWActiveProject().c_str());

    char* ptr = strstr(code_src, "picsimlab_workspace");
    if (ptr && (ptr > code_src) && PICSimLab.SystemCmd(PSC_DIREXISTS, PICSimLab.GetPzwTmpdir())) {
        char buff[1023];
        strncpy(buff, PICSimLab.GetPzwTmpdir(), sizeof(buff) - 1);
        buff[sizeof(buff) - 1] = 0;
        strncat(buff, ptr - 1, sizeof(buff) - strlen(buff) - 1);
        strncpy(code_src, buff, sizeof(code_src) - 1);
        code_src[sizeof(code_src) - 1] = 0;
        pboard->SetPWActiveProject(code_src);
    }

    if (show_readme) {
        snprintf(fzip, 1279, "%s/Readme.html", home);
        if (SystemCmd(PSC_FILEEXISTS, fzip)) {
#ifndef __EMSCRIPTEN__
#ifdef EXT_BROWSER
            SystemCmd(PSC_LAUNCHDEFAULTBROWSER, ("file://" + std::string(fzip)).c_str());
#else   // EXT_BROWSER
            Window2.html1.SetLoadFile(fzip);
            Window2.Show();
#endif  // EXT_BROWSER
#endif  //__EMSCRIPTEN__
        } else {
            snprintf(fzip, 1279, "%s/Readme.txt", home);
            if (SystemCmd(PSC_FILEEXISTS, fzip)) {
#ifndef __EMSCRIPTEN__
#ifdef EXT_BROWSER
                SystemCmd(PSC_LAUNCHDEFAULTBROWSER, ("file://" + std::string(fzip)).c_str());
#else   // EXT_BROWSER
                Window2.html1.SetLoadFile(fzip);
                Window2.Show();
#endif  // EXT_BROWSER
#endif  //__EMSCRIPTEN__
            }
        }
    }
    return 0;
}

int CPICSimLab::SaveWorkspace(std::string fnpzw, const int override) {
    char tmpdir[1024];
    char home[1024];
    char fname[2048];
    char fname_[2048];
    char code_src[512];

#if !defined(__EMSCRIPTEN__)
    if (SystemCmd(PSC_FILEEXISTS, fnpzw.c_str()) && !override) {
        char bname[512];
        SystemCmd(PSC_BASENAME, fnpzw.c_str(), bname);
        if (!SystemCmd(PSC_SHOWDIALOG, (std::string("Overwriting file: ") + bname + "?").c_str())) {
            return 1;
        }
    }
#endif

    SetWorkspaceFileName(fnpzw);

    SystemCmd(PSC_GETUSERDATADIR, "picsimlab", home);
    snprintf(fname, 1279, "%s/picsimlab.ini", home);
    PrefsSaveToFile(fname);

    char btdir[512];
    SystemCmd(PSC_GETTEMPDIR, "PICSimLab", btdir);
    snprintf(tmpdir, 1023, "%s/picsimlab-XXXXXX", btdir);
    close(mkstemp(tmpdir));
    unlink(tmpdir);
    SystemCmd(PSC_CREATEDIR, tmpdir);

    if (strlen(pzwtmpdir) && SystemCmd(PSC_DIREXISTS, pzwtmpdir)) {
        char codedir[2048];
        SystemCmd(PSC_COPYDIRS, pzwtmpdir, tmpdir);
        snprintf(codedir, 2047, "%s/picsimlab_workspace/code/", tmpdir);
        SystemCmd(PSC_REMOVEDIR, codedir);
    }

    strncpy(home, tmpdir, sizeof(home) - 1);
    home[sizeof(home) - 1] = 0;
    strncat(home, "/picsimlab_workspace", sizeof(home) - strlen(home) - 1);

    SystemCmd(PSC_CREATEDIR, home);

    snprintf(code_src, sizeof(code_src), "%s", pboard->GetPWActiveProject().c_str());

#ifdef _WIN_
    char* code_src_p = code_src;
    while (*code_src_p) {
        if (*code_src_p == '\\') {
            *code_src_p = '/';
        }
        code_src_p++;
    }
#endif

    if ((strlen(code_src) > 2) && (SystemCmd(PSC_DIREXISTS, code_src))) {
        char code_dst[512];

        code_dst[0] = 0;
        char* last_slash = strrchr(code_src, '/');
        if (last_slash && (strlen(last_slash) > 2)) {
            snprintf(code_dst, sizeof(code_dst), "%s", last_slash + 1);
        } else {
            snprintf(code_dst, sizeof(code_dst), "%s", code_src);
            size_t code_dst_len = strlen(code_dst);
            if (code_dst_len > 0) {
                code_dst[code_dst_len - 1] = 0;
            }
            last_slash = strrchr(code_dst, '/');
            if (last_slash) {
                memmove(code_dst, last_slash + 1, strlen(last_slash + 1) + 1);
            }
        }
        snprintf(fname, 2047, "%s/code/%s/", home, code_dst);

        SystemCmd(PSC_CREATEDIRS, fname);
        SystemCmd(PSC_COPYDIRS, code_src, fname);

        pboard->SetPWActiveProject(fname);

        if (!pboard->GetPWProjectType().compare("PlatformIO IDE for VSCode")) {
            snprintf(fname, sizeof(fname), "%s/code/%s/.pio", home, code_dst);
            SystemCmd(PSC_REMOVEDIR, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/test/__pycache__", home, code_dst);
            SystemCmd(PSC_REMOVEDIR, fname);

            snprintf(fname, sizeof(fname), "%s/code/%s/.vscode/c_cpp_properties.json", home, code_dst);
            SystemCmd(PSC_REMOVEFILE, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/.vscode/launch.json", home, code_dst);
            SystemCmd(PSC_REMOVEFILE, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/sdkconfig.PICSimLab", home, code_dst);
            SystemCmd(PSC_REMOVEFILE, fname);
        } else if (!pboard->GetPWProjectType().compare("MPLAB X IDE")) {
            snprintf(fname, sizeof(fname), "%s/code/%s/dist/", home, code_dst);
            SystemCmd(PSC_REMOVEDIR, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/build/", home, code_dst);
            SystemCmd(PSC_REMOVEDIR, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/debug/", home, code_dst);
            SystemCmd(PSC_REMOVEDIR, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/nbproject/private/", home, code_dst);
            SystemCmd(PSC_REMOVEDIR, fname);

            snprintf(fname, sizeof(fname), "%s/code/%s/nbproject/Makefile-variables.mk", home, code_dst);
            SystemCmd(PSC_REMOVEFILE, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/nbproject/Makefile-local-default.mk", home, code_dst);
            SystemCmd(PSC_REMOVEFILE, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/nbproject/Makefile-impl.mk", home, code_dst);
            SystemCmd(PSC_REMOVEFILE, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/nbproject/Makefile-genesis.properties", home, code_dst);
            SystemCmd(PSC_REMOVEFILE, fname);
            snprintf(fname, sizeof(fname), "%s/code/%s/nbproject/Makefile-default.mk", home, code_dst);
            SystemCmd(PSC_REMOVEFILE, fname);
        }
    }

    // write options
    snprintf(fname, 1279, "%s/picsimlab.ini", home);
    PrefsClear();
    SavePrefs("picsimlab_version", _VERSION_);
    SavePrefs("picsimlab_lab", boards_list[lab].name_);
    SavePrefs("picsimlab_debug", std::to_string(GetDebugStatus()));
    SavePrefs("picsimlab_debugt", std::to_string(GetDebugType()));
    SavePrefs("picsimlab_debugp", std::to_string(GetDebugPort()));
    SavePrefs("picsimlab_c_dev", std::to_string(GetCheckForDevelVersionUpdate()));
    if (OnSavePrefs) {
        (*OnSavePrefs)();
    }
    SavePrefs("picsimlab_scale", std::to_string(scale));
    SavePrefs("osc_on", std::to_string(pboard->GetUseOscilloscope()));
    SavePrefs("spare_on", std::to_string(pboard->GetUseSpareParts()));
    SavePrefs("picsimlab_lfile", " ");

    time_t now = time(NULL);
    char date_str[26];

#if defined(_WIN_)
    if (ctime_s(date_str, sizeof(date_str), &now) == 0)
#else
    if (ctime_r(&now, date_str) != NULL)
#endif
    {
        date_str[24] = 0;
    } else {
        strcpy(date_str, "date_str error");
    }

    if (pzw_creation_date.length() > 2) {
        SavePrefs("pzw_creation_date", pzw_creation_date);
    } else {
        SavePrefs("pzw_creation_date", date_str);
    }
    SavePrefs("pzw_modify_date", date_str);

    pboard->WritePreferences();

    if (pboard->GetUseOscilloscope())
        Oscilloscope.WritePreferences();

    if (pboard->GetUseSpareParts()) {
        SpareParts.WritePreferences();
    }

    PrefsSaveToFile(fname);

    // write memory

    snprintf(fname, 1279, "%s/mdump_%s_%s.hex", home, boards_list[lab_].name_, (const char*)proc_.c_str());

    printf("[%10.3f] PICSimLab: Saving \"%s\"\n", PICSimLab.GetElapsedSeconds(), fname);

    SystemCmd(PSC_REMOVEFILE, fname);

    // change .hex to .bin
    strncpy(fname_, fname, 2048);
    fname_[strlen(fname) - 3] = 0;
    strcat(fname_, "bin");
    SystemCmd(PSC_REMOVEFILE, fname_);
    // change .hex to .bak
    strncpy(fname_, fname, 2048);
    fname_[strlen(fname) - 3] = 0;
    strcat(fname_, "bak");
    SystemCmd(PSC_REMOVEFILE, fname_);
    // change .hex to .efuse
    strncpy(fname_, fname, 2048);
    fname_[strlen(fname) - 3] = 0;
    strcat(fname_, "efuse");
    SystemCmd(PSC_REMOVEFILE, fname_);

    pboard->MDumpMemory(fname);

    // write spare part config
    snprintf(fname, 1279, "%s/parts_%s.pcf", home, boards_list[lab_].name_);
    if (SpareParts.GetLoadConfigFile().length() > 0) {
        if (SystemCmd(PSC_FILEEXISTS, SpareParts.GetLoadConfigFile().c_str())) {
            SystemCmd(PSC_COPYFILE, SpareParts.GetLoadConfigFile().c_str(), fname);
        }
    } else {
        SpareParts.SaveConfig(fname);
    }
    snprintf(fname, sizeof(fname), "%s/palias_%s.ppa", home, boards_list[lab_].name_);
    SpareParts.SavePinAlias(fname);

    SystemCmd(PSC_ZIPDIR, home, (void*)fnpzw.c_str());

    SystemCmd(PSC_REMOVEDIR, tmpdir);

    SystemCmd(PSC_GETUSERDATADIR, "picsimlab", home);
    snprintf(fname, 1279, "%s/picsimlab.ini", home);
    PrefsClear();
    PrefsLoadFromFile(fname);
    pboard->SetPWActiveProject(code_src);

#ifdef __EMSCRIPTEN__
    EM_ASM_(
        {
            var filename = UTF8ToString($0);
            var buf = FS.readFile(filename);
            var blob = new Blob([buf], { "type" : "application/octet-stream" });
            var text = URL.createObjectURL(blob);

            var element = document.createElement('a');
            element.setAttribute('href', text);
            element.setAttribute('download', filename);

            element.style.display = 'none';
            document.body.appendChild(element);

            element.click();

            document.body.removeChild(element);
            URL.revokeObjectURL(text);
        },
        fnpzw.c_str());
#endif

    return 0;
}

void CPICSimLab::SetSimulationRun(int run) {
    if (run) {
        pboard->MSetSimulationRun(1);
        status &= ~ST_DI;
    } else {
        status |= ST_DI;
        pboard->MSetSimulationRun(0);
    }
}

int CPICSimLab::GetSimulationRun(void) {
    return (status & ST_DI) == 0;
}

void CPICSimLab::Configure(const char* home, int use_default_board, int create, const char* lfile,
                           const int disable_debug) {
    char fname[2048];
    char fname_[2048];

    std::string pname;
    std::string pvalue;

    int i;
    int lc;
    int ivalue;
    int load_demo = 0;

    int osc_on = 0;
    int spare_on = 0;

    std::string sstatus;

    if (Instance && !HOME.compare(home)) {
        snprintf(fname, 1023, "%s/picsimlab_%i.ini", home, Instance);
    } else {
        snprintf(fname, 1023, "%s/picsimlab.ini", home);
    }
    SERIALDEVICE[0] = ' ';
    SERIALDEVICE[1] = 0;
#ifdef _USE_PICSTARTP_
    PROGDEVICE[0] = ' ';
    PROGDEVICE[1] = 0;
#endif
    DeleteBoard();

    PrefsClear();
    if (SystemCmd(PSC_FILEEXISTS, fname)) {
        printf("[%10.3f] PICSimLab: Load Config from file \"%s\"\n", PICSimLab.GetElapsedSeconds(), fname);
        if (PrefsLoadFromFile(fname)) {
            for (lc = 0; lc < (int)PrefsGetLinesCount(); lc++) {
                if (!SplitPrefsLine(PrefsGetLine(lc), pname, pvalue)) {
                    continue;
                }
                std::vector<char> name_buf(pname.begin(), pname.end());
                name_buf.push_back('\0');
                std::vector<char> value_buf(pvalue.begin(), pvalue.end());
                value_buf.push_back('\0');

                char* name = name_buf.data();
                char* value = value_buf.data();
#ifndef _WIN_
                if (!strcmp("picsimlab_lser", name)) {
                    if (!CopyPrefString(SERIALDEVICE, sizeof(SERIALDEVICE), pvalue)) {
                        printf("[%10.3f] PICSimLab: Serial device name too long, truncated to \"%s\"!\n",
                               PICSimLab.GetElapsedSeconds(), SERIALDEVICE);
                    }
                }
#ifdef _USE_PICSTARTP_
                if (!strcmp("picsimlab_lprog", name)) {
                    if (!CopyPrefString(PROGDEVICE, sizeof(PROGDEVICE), pvalue)) {
                        printf("[%10.3f] PICSimLab: Programmer device name too long, truncated to \"%s\"!\n",
                               PICSimLab.GetElapsedSeconds(), PROGDEVICE);
                    }
                }
#endif
#else
                if (!strcmp("picsimlab_wser", name)) {
                    if (!CopyPrefString(SERIALDEVICE, sizeof(SERIALDEVICE), pvalue)) {
                        printf("[%10.3f] PICSimLab: Serial device name too long, truncated to \"%s\"!\n",
                               PICSimLab.GetElapsedSeconds(), SERIALDEVICE);
                    }
                }
#ifdef _USE_PICSTARTP_
                if (!strcmp("picsimlab_wprog", name)) {
                    if (!CopyPrefString(PROGDEVICE, sizeof(PROGDEVICE), pvalue)) {
                        printf("[%10.3f] PICSimLab: Programmer device name too long, truncated to \"%s\"!\n",
                               PICSimLab.GetElapsedSeconds(), PROGDEVICE);
                    }
                }
#endif
#endif

                if (!strcmp(name, "picsimlab_lab")) {
                    if (use_default_board == 1) {
                        SetLabs(DEFAULT_BOARD, DEFAULT_BOARD);
                    } else {
                        for (i = 0; i < BOARDS_LAST; i++) {
                            if (!strcmp(boards_list[i].name_, value)) {
                                break;
                            }
                        }
                        SetLabs(i, i);
                        if (lab == BOARDS_LAST) {
                            RegisterError("PICSimLab",
                                          std::string("Invalid board ") + value + "!\n Using default board!");
                            SetLabs(DEFAULT_BOARD, DEFAULT_BOARD);
                            SetWorkspaceFileName("");
                        }
                    }
                    SetBoard(create_board(&lab, &lab_));
                    if (pboard->GetScale() < GetScale()) {
                        SetScale(pboard->GetScale());
                    } else {
                        pboard->SetScale(GetScale());
                    }
                    SetJUMPSTEPS(DEFAULTJS);
                    SetClock(pboard->GetDefaultClock());
                }

                if (!strcmp(name, "picsimlab_debug")) {
#ifndef NO_DEBUG
                    int debug_ = 0;

                    if (ParseIntPref(pvalue, debug_)) {
                        if (disable_debug) {
                            debug_ = 0;
                        }
                        SetDebugStatus(debug_);
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid picsimlab_debug \"%s\" ignored!\n",
                               PICSimLab.GetElapsedSeconds(), pvalue.c_str());
                    }
#endif
                }

                if (!strcmp(name, "picsimlab_debugt")) {
                    int debug_type_;
                    if (ParseIntPref(pvalue, debug_type_)) {
                        SetDebugType(debug_type_);
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid picsimlab_debugt \"%s\" ignored!\n",
                               PICSimLab.GetElapsedSeconds(), pvalue.c_str());
                    }
                }

                if (!strcmp(name, "picsimlab_c_dev")) {
                    if (ParseIntPref(pvalue, ivalue)) {
                        SetCheckForDevelVersionUpdate(ivalue != 0);
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid picsimlab_c_dev \"%s\" ignored!\n",
                               PICSimLab.GetElapsedSeconds(), pvalue.c_str());
                    }
                }

                if (!strcmp(name, "osc_on")) {
                    if (ParseIntPref(pvalue, ivalue)) {
                        osc_on = (ivalue != 0) ? 1 : 0;
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid osc_on \"%s\" ignored!\n", PICSimLab.GetElapsedSeconds(),
                               pvalue.c_str());
                    }
                }

                if (!strcmp(name, "spare_on")) {
                    if (ParseIntPref(pvalue, ivalue)) {
                        spare_on = (ivalue != 0) ? 1 : 0;
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid spare_on \"%s\" ignored!\n", PICSimLab.GetElapsedSeconds(),
                               pvalue.c_str());
                    }
                }

                if (!strcmp(name, "picsimlab_scale")) {
                    double s;
                    if (ParseDoublePref(pvalue, s)) {
                        SetScale(s);
                        if (pboard) {
                            pboard->SetScale(GetScale());
                        }
                        printf("[%10.3f] PICSimLab: Window scale %5.2f \n", PICSimLab.GetElapsedSeconds(), GetScale());
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid picsimlab_scale \"%s\" ignored!\n",
                               PICSimLab.GetElapsedSeconds(), pvalue.c_str());
                    }
                }

                if (!strcmp(name, "picsimlab_dsr_reset")) {
                    if (ParseIntPref(pvalue, ivalue)) {
                        use_dsr_reset = (ivalue != 0) ? 1 : 0;
                    } else {
                        printf("[%10.3f] PICSimLab: Invalid picsimlab_dsr_reset \"%s\" ignored!\n",
                               PICSimLab.GetElapsedSeconds(), pvalue.c_str());
                    }
                }

                if (!strcmp(name, "picsimlab_lpath")) {
                    SetPath(pvalue);
                }

                if (!strcmp(name, "picsimlab_lfile")) {
                    SetFNAME(pvalue);
                }

                if (!strcmp(name, "picsimlab_pw_vscodep")) {
                    SetPWVscodePath(pvalue);
                }

                if (!strcmp(name, "picsimlab_pw_mplabxp")) {
                    SetPWMplabxPath(pvalue);
                }

                if (!strcmp(name, "picsimlab_lwsfn")) {
                    if (pvalue.length() > 2) {
                        SetLastWorkspaceFileName(pvalue);
                    } else {
                        SetLastWorkspaceFileName("");
                    }
                }

                if (!strcmp(name, "picsimlab_ltmpdir")) {
                    if (pvalue.length() > 2) {
                        if (!CopyPrefString(lastpzwtmpdir, sizeof(lastpzwtmpdir), pvalue)) {
                            printf("[%10.3f] PICSimLab: Temporary directory name too long, truncated!\n",
                                   PICSimLab.GetElapsedSeconds());
                        }
                    } else {
                        lastpzwtmpdir[0] = 0;
                    }
                }

                if (pboard) {
                    pboard->ReadPreferences(name, value);
                }

                if (OnReadPreferences) {
                    (*OnReadPreferences)(name, value, create);
                }

                Oscilloscope.ReadPreferences(name, value);
                SpareParts.ReadPreferences(name, value);
            }
        }
    }

    if (pboard == NULL) {
        printf("[%10.3f] PICSimLab: Error open config file \"%s\"!\n", PICSimLab.GetElapsedSeconds(), fname);

        SetLabs(DEFAULT_BOARD, DEFAULT_BOARD);  // default
        SetBoard(boards_list[lab].bcreate());
        SetJUMPSTEPS(DEFAULTJS);
        SetClock(pboard->GetDefaultClock());

        strcpy(SERIALDEVICE, "None");
#ifdef _USE_PICSTARTP_
        strcpy(PROGDEVICE, "None");
#endif
    }

    /*
    if ((OnConfigure)) {
        (*OnConfigure)();
    }
    */

    pboard->MSetSerial(SERIALDEVICE);

    if (lfile) {
        if (SystemCmd(PSC_FILEEXISTS, lfile)) {
            if (!CopyPrefString(fname, sizeof(fname), lfile)) {
                printf("[%10.3f] PICSimLab: File name too long, truncated!\n", PICSimLab.GetElapsedSeconds());
            }
        } else {
            RegisterError("PICSimLab:", std::string("File Not found \n\"") + lfile + "\"\n loading default.");
            if (Instance && !HOME.compare(home)) {
                snprintf(fname, sizeof(fname), "%s/mdump_%s_%s_%i.hex", home, boards_list[lab].name_,
                         (const char*)pboard->GetProcessorName().c_str(), Instance);
            } else {
                snprintf(fname, sizeof(fname), "%s/mdump_%s_%s.hex", home, boards_list[lab].name_,
                         (const char*)pboard->GetProcessorName().c_str());
            }
        }
    } else {
        if (Instance && !HOME.compare(home)) {
            snprintf(fname, sizeof(fname), "%s/mdump_%s_%s_%i.hex", home, boards_list[lab].name_,
                     (const char*)pboard->GetProcessorName().c_str(), Instance);
        } else {
            snprintf(fname, sizeof(fname), "%s/mdump_%s_%s.hex", home, boards_list[lab].name_,
                     (const char*)pboard->GetProcessorName().c_str());
        }
    }

    printf("[%10.3f] PICSimLab: Using board \"%s\"\n", PICSimLab.GetElapsedSeconds(), boards_list[lab].name);
    printf("[%10.3f] PICSimLab: Instance number %i\n", PICSimLab.GetElapsedSeconds(), Instance);
    printf("[%10.3f] PICSimLab: Opening \"%s\"\n", PICSimLab.GetElapsedSeconds(), fname);

    // change .hex to .bin
    if (CopyPrefString(fname_, sizeof(fname_), fname)) {
        size_t flen = strlen(fname_);
        if (flen > 3) {
            fname_[flen - 3] = 0;
            strncat(fname_, "bin", sizeof(fname_) - strlen(fname_) - 1);
        }
    }

    if (!((SystemCmd(PSC_FILEEXISTS, fname)) || (SystemCmd(PSC_FILEEXISTS, fname_)))) {
        printf("[%10.3f] PICSimLab: File not found! Creating new empty file. \n", PICSimLab.GetElapsedSeconds());
        if (!pboard->GetDefaultProcessor().compare(pboard->GetProcessorName())) {
            load_demo = 1;
        }
    }

    switch (pboard->MInit(pboard->GetProcessorName().c_str(), fname, GetNSTEP() * NSTEPKF)) {
        // case HEX_NFOUND:
        //     break;
        case HEX_CHKSUM:
            printf("[%10.3f] PICSimLab: File checksum error!\n", PICSimLab.GetElapsedSeconds());
            pboard->MEraseFlash();
            break;
    }

    SetProcessorName(pboard->GetProcessorName());

#ifdef _USE_PICSTARTP_
    if (prog_init() >= 0)
        sstatus = "PStart:  Ok ";
    else
        sstatus = "PStart:Error";
#else
    sstatus = "";
#endif

    UpdateStatus(PS_RUN, "Running...");

    WindowCmd(PW_MAIN, NULL, PWA_APPPROCESSEVENTS, NULL);

    Oscilloscope.SetBoard(pboard);
    Oscilloscope.SetBaseTimer();
    Oscilloscope.UpdatePinList();

    pboard->SetUseOscilloscope(osc_on);
    pboard->SetUseSpareParts(spare_on);

    if (Instance && !HOME.compare(home)) {
        snprintf(fname, sizeof(fname), "%s/parts_%s_%i.pcf", home, boards_list[lab].name_, Instance);
    } else {
        snprintf(fname, sizeof(fname), "%s/parts_%s.pcf", home, boards_list[lab].name_);
    }
    SpareParts.LoadConfig(fname, disable_debug);
    if (Instance && !HOME.compare(home)) {
        snprintf(fname, sizeof(fname), "%s/palias_%s_%i.ppa", home, boards_list[lab_].name_, Instance);
    } else {
        snprintf(fname, sizeof(fname), "%s/palias_%s.ppa", home, boards_list[lab_].name_);
    }
    SpareParts.LoadPinAlias(fname);

    if ((OnConfigure)) {
        (*OnConfigure)();
    } else {
        pboard->Reset();
    }

    printf("[%10.3f] PICSimLab: Debug On=%i  Type=%s Port=%i\n", PICSimLab.GetElapsedSeconds(), debug,
           (debug_type) ? "GDB" : "MDB", GetDebugPort());

#ifdef NO_DEBUG
    UpdateStatus(PS_DEBUG, " ");
#else
    if (GetDebugStatus()) {
        int ret = pboard->DebugInit(GetDebugType());
        if (ret < 0) {
            UpdateStatus(PS_DEBUG, sstatus + "Debug: Error");
        } else {
            UpdateStatus(PS_DEBUG, sstatus + "Debug: " + pboard->GetDebugName() + ":" + std::to_string(GetDebugPort()));
        }
    } else {
        UpdateStatus(PS_DEBUG, sstatus + "Debug: Off");
    }
#endif

#ifndef __EMSCRIPTEN__
    printf("[%10.3f] PICSimLab: Remote Control Port %i\n", PICSimLab.GetElapsedSeconds(), GetRemotecPort());
    rcontrol_init(GetRemotecPort() + Instance);
#endif

    if (use_default_board == 2) {
        char btdir[256];
        SystemCmd(PSC_GETTEMPDIR, "PICSimLab", btdir);
        std::string fbackup = std::string(btdir) + "/backup_" + std::string(boards_list[GetLab()].name) + "_" +
                              std::to_string(time(NULL)) + ".pzw";
        SaveWorkspace(fbackup);
        SetWorkspaceFileName("");
    }

    if (load_demo || (use_default_board == 2)) {
        std::string fdemo = GetSharePath() + "boards/" + std::string(boards_list[GetLab()].name) + "/demo.pzw";

        if (SystemCmd(PSC_FILEEXISTS, fdemo.c_str())) {
            printf("[%10.3f] PICSimLab: Loading board demonstration code.\n", PICSimLab.GetElapsedSeconds());
            LoadWorkspace(fdemo, 0);
            SetWorkspaceFileName("");
        }
    } else if (GetNeedReboot()) {
        if (Workspacefn.length() < 2) {
            SetWorkspaceFileName(GetLastWorkspaceFileName());
            SetLastWorkspaceFileName("");
            strncpy(pzwtmpdir, lastpzwtmpdir, 1024);
            lastpzwtmpdir[0] = 0;
        }
    }
}

double CPICSimLab::GetIdleMs(void) {
    return idle_ms;
}

void CPICSimLab::SetIdleMs(double im) {
    idle_ms = im;
}

double CPICSimLab::GetElapsedSeconds(void) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start_time).count();
}

void CPICSimLab::SetToDestroy(int reason) {
    settodestroy.store(reason);
}

std::string CPICSimLab::GetSupportedBoards(void) {
    std::string boards = "";
    for (int i = 0; i < BOARDS_LAST; i++) {
        boards += " ";
        boards += boards_list[i].name_;
        boards += ",";
    }
    return boards;
}

int CPICSimLab::LoadHexFile(std::string fname, const int saveold) {
    int pa;
    int ret = 0;

    pa = GetMcuPwr();
    SetMcuPwr(0);
    while (status & ST_TH)
        usleep(100);  // wait thread

    status |= ST_DI;
    msleep(BASETIMER);
    if (tgo)
        tgo = 1;
    while (status & (ST_TH | ST_T1)) {
        msleep(1);
        WindowCmd(PW_MAIN, NULL, PWA_APPPROCESSEVENTS, NULL);
    }

    if (GetNeedReboot()) {
        char cmd[4096];
        snprintf(cmd, sizeof(cmd), " %s %s \"%s\"", boards_list[GetLab()].name_,
                 (const char*)GetBoard()->GetProcessorName().c_str(), (const char*)fname.c_str());
        EndSimulation(saveold, cmd);
    }

    GetBoard()->MEnd();
    GetBoard()->MSetSerial(SERIALDEVICE);

    switch (GetBoard()->MInit(GetBoard()->GetProcessorName().c_str(), fname.c_str(), GetNSTEP() * NSTEPKF)) {
        case HEX_NFOUND:
            RegisterError("PICSimLab", "Hex file not found!");
            SetMcuRun(0);
            break;
        case HEX_CHKSUM:
            RegisterError("PICSimLab", "Hex file checksum error!");
            GetBoard()->MEraseFlash();
            SetMcuRun(0);
            break;
        case 0:
            SetMcuRun(1);
            break;
    }

    GetBoard()->Reset();

    if (OnLoadHexFile) {
        (*OnLoadHexFile)(fname);
    }

    ret = !GetMcuRun();

    SetMcuPwr(pa);
    status &= ~ST_DI;

#ifdef NO_DEBUG
    UpdateStatus(PS_DEBUG, " ");
#else
    if (GetDebugStatus()) {
        int dret = GetBoard()->DebugInit(GetDebugType());
        if (dret < 0) {
            UpdateStatus(PS_DEBUG, "Debug: Error");
        } else {
            UpdateStatus(PS_DEBUG, "Debug: " + GetBoard()->GetDebugName() + ":" +
                                       std::to_string(GetDebugPort() + GetInstanceNumber()));
        }
    } else {
        UpdateStatus(PS_DEBUG, "Debug: Off");
    }
#endif

    return ret;
}

void* CPICSimLab::UpdateGUI(const int id, const PICSimlabGUIType type, const PICSimlabGUIAction action,
                            const void* arg) {
    if (OnUpdateGUI) {
        return (*OnUpdateGUI)(id, type, action, arg);
    }
    return NULL;
}

int CPICSimLab::WindowCmd(const int id, const char* ControlName, const PICSimLabWindowAction action, const char* Value,
                          void* ReturnBuff) {
    if (PICSimLab.OnWindowCmd) {
        return (*PICSimLab.OnWindowCmd)(id, ControlName, action, Value, ReturnBuff);
    } else {
        printf("[%10.3f] Error: CPICSimLab::WindowCmd missing !\n", PICSimLab.GetElapsedSeconds());
    }
    return -1;
}

int CPICSimLab::SystemCmd(const PICSimLabSystemCmd cmd, const char* Arg, void* ReturnBuff) {
    if (PICSimLab.OnSystemCmd) {
        return (*PICSimLab.OnSystemCmd)(cmd, Arg, ReturnBuff);
    } else {
        printf("[%10.3f] Error: CPICSimLab::SystemCmd missing !\n", PICSimLab.GetElapsedSeconds());
    }
    return -1;
}
