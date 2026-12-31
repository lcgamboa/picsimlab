/* ########################################################################

   PICSimLab - Programmable IC Simulator Laboratory

   ########################################################################

   Copyright (c) : 2010-2026  Luis Claudio Gambôa Lopes <lcgamboa@yahoo.com>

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

// Spare parts

#include "spareparts.h"
#include "oscilloscope.h"
#include "picsimlab.h"

#include <unistd.h>

// Global objects;
CSpareParts SpareParts;

CSpareParts::CSpareParts() {
    pboard = NULL;
    partsc = 0;
    partsc_aup = 0;
    useAlias = 0;
    alias_fname = "";
    scale = 1.0;
    LoadConfigFile = "";
    fdtype = -1;
    PartOnDraw = -1;
    bgcolor = "#323232";
    need_update = 0;

    OnCanvasCmd = NULL;
    OnWindowCmd = NULL;
}

void CSpareParts::Init(void) {}

void CSpareParts::SetUpdateAll(const int update) {
    if (update) {
        for (unsigned int i = 0; i < partsc; i++) {
            parts[i]->SetUpdate(1);
#if defined(_LX_SDL3) || defined(__EMSCRIPTEN__)
            if (parts[i]->GetScale() != GetScale()) {
                parts[i]->SetScale(GetScale());
            } else {
                parts[i]->ReloadPartImage();
            }
#endif
        }
    }
    need_update = update;
}

part* CSpareParts::GetPart(const unsigned int partn) {
    if (partn < (unsigned int)partsc) {
        return parts[partn];
    }
    return NULL;
}

part* CSpareParts::AddPart(const char* partname, const int x, const int y) {
    if (partsc >= MAX_PARTS) {
        PICSimLab.RegisterError("PICSimLab", "Maximum number of spare parts reached!");
        return NULL;
    }

    part* newpart = create_part(partname, x, y, pboard, partsc);
    parts[partsc] = newpart;
    if (parts[partsc] == NULL) {
        PICSimLab.RegisterError("PICSimLab", "Erro creating part: " + std::string(partname));
    } else {
        parts[partsc]->SetScale(GetScale());
        parts[partsc]->Reset();
        partsc++;
    }

    return newpart;
}

void CSpareParts::DeleteParts(void) {
    int partsc_ = partsc;
    partsc = 0;
    partsc_aup = 0;
    useAlias = 0;

    for (unsigned int partn = partsc_ - 1; partn < MAX_PARTS; partn--) {
        delete parts[partn];
        parts[partsc_] = NULL;
        CanvasCmd({.partn = partn, .cmd = CC_DELETE});
    }
}

void CSpareParts::ClearPinAlias(void) {
    for (int i = 0; i < MAX_PIN_COUNT; i++) {
        PinAlias[i] = PinNames[i];
    }
}

void CSpareParts::ResetPullupBus(unsigned char pin) {
    if (pin < IOINIT) {
        pullup_bus[pin]++;  // count i2c devices in bus
    }
}

void CSpareParts::SetPullupBus(unsigned char pin, unsigned char value) {
    if (pin < IOINIT) {
        pullup_bus[pin] &= value;
    }
}

unsigned char CSpareParts::GetPullupBus(unsigned char pin) {
    if (pin < IOINIT)
        return pullup_bus[pin];
    else
        return 0;
}

std::string CSpareParts::GetPinsNames(void) {
    std::string Items = "0  NC,";
    std::string spin;

    for (unsigned int i = 1; i <= pboard->MGetPinCount(); i++) {
        if (useAlias) {
            spin = PinAlias[i];
        } else {
            spin = PinNames[i];
        }
        if (PinNames[i].compare("error")) {
            Items = Items + std::to_string(i) + "  " + spin + ",";
        }
    }
    for (int i = IOINIT; i < MAX_PIN_COUNT; i++) {
        if (useAlias) {
            spin = PinAlias[i];
        } else {
            spin = PinNames[i];
        }
        if (PinNames[i].length() > 0) {
            Items = Items + std::to_string(i) + "  " + spin + ",";
        }
    }
    return Items;
}

std::string CSpareParts::GetPinName(unsigned char pin) {
    if (!pin)
        return "NC";
    if (!pboard)
        return "NC";

    if (pin <= pboard->MGetPinCount()) {
        if (useAlias) {
            return PinAlias[pin];
        } else {
            return PinNames[pin];
        }
    } else {
        if (useAlias) {
            return PinAlias[pin];
        } else {
            return PinNames[pin] + "-" + std::to_string(pin);
        }
    }
}

const picpin* CSpareParts::GetPinsValues(void) {
    return Pins;
}

void CSpareParts::SetPin(unsigned char pin, unsigned char value) {
    if (pin) {
        if ((pin > PinsCount)) {
            Pins[pin - 1].lsvalue = value;  // for open collector simulation
        }

        if ((Pins[pin - 1].dir) && ((Pins[pin - 1].value != value))) {
            if ((pin > PinsCount)) {
                Pins[pin - 1].value = value;
            } else {
                pboard->MSetPin(pin, value);
            }
        }
    }
}

void CSpareParts::SetPinDOV(unsigned char pin, unsigned char ovalue) {
    if (pin) {
        if (Pins[pin - 1].ovalue != ovalue) {
            if ((pin > PinsCount)) {
                Pins[pin - 1].ovalue = ovalue;
            } else {
                pboard->MSetPinDOV(pin, ovalue);
            }
        }
    }
}

void CSpareParts::SetPinDir(unsigned char pin, unsigned char dir) {
    if (pin) {
        if (Pins[pin - 1].dir != dir) {
            if ((pin > PinsCount)) {
                Pins[pin - 1].dir = dir;
            }
        }
    }
}

void CSpareParts::WritePin(unsigned char pin, unsigned char value) {
    if (pin > PinsCount) {
        Pins[pin - 1].lsvalue = value;  // for open collector simulation
        Pins[pin - 1].value = value;
    }
}

void CSpareParts::WritePinA(unsigned char pin, unsigned char avalue) {
    if (pin > PinsCount) {
        Pins[pin - 1].avalue = avalue;
    }
}

void CSpareParts::WritePinOA(unsigned char pin, unsigned short oavalue) {
    if (pin > PinsCount) {
        if (oavalue > 255)
            oavalue = 255;
        Pins[pin - 1].oavalue = oavalue;
    }
}

void CSpareParts::SetAPin(unsigned char pin, float value) {
    pboard->MSetAPin(pin, value);
    if (pin > PinsCount) {
        Pins[pin - 1].avalue = value;
    }
}

unsigned char CSpareParts::RegisterIOpin(std::string pname, unsigned char pin, unsigned char dir) {
    unsigned char ppin = IOINIT;

    if (pin >= IOINIT) {
        ppin = pin;
    }
#ifdef LEGACY081
    else if (pin >= 70)  // legacy
    {
        ppin = pin;
    }
#endif

    while ((PinNames[ppin].length() > 0) && (ppin)) {
        ppin++;
    }

    if (ppin) {
        PinNames[ppin] = pname;
        if ((PinAlias[ppin].length() == 0) || (PinAlias[ppin][0] == ' ')) {
            PinAlias[ppin] = pname;
        }
        SetPinDir(ppin, dir);
    }

    return ppin;
}

unsigned char CSpareParts::UnregisterIOpin(unsigned char pin) {
    if (PinNames[pin].length() > 0) {
        if (!strncmp(PinNames[pin].c_str(), PinAlias[pin].c_str(), PinNames[pin].size())) {
            PinAlias[pin] = " ";
        }
        PinNames[pin] = "";
        return 1;
    }
    return 0;
}

bool CSpareParts::SavePinAlias(std::string fname) {
    char temp[256];
    std::string pin;
    std::string alias;
    std::vector<std::string> lalias;
    lalias.clear();
    lalias.push_back(
        "//N-PinName -Alias   --The pin name alias must start in column fourteen and have size less than seven chars ");
    for (int i = 1; i < MAX_PIN_COUNT; i++) {
        pin = PinNames[i].substr(0, 7);
        if (!pin.size())
            pin = " ";
        alias = PinAlias[i].substr(0, 7);
        if (!alias.size())
            alias = " ";
        snprintf(temp, 256, "%03i-%-7s -%-7s", i, pin.c_str(), alias.c_str());
        lalias.push_back(temp);
    }
    return SaveToFile(lalias, fname.c_str());
}

bool CSpareParts::LoadPinAlias(std::string fname, unsigned char show_error_msg) {
    if (!show_error_msg) {
        if (!PICSimLab.SystemCmd(PSC_FILEEXISTS, fname.c_str())) {
            return 0;
        }
    }
    std::vector<std::string> alias;
    std::string line;
    alias.clear();
    if (LoadFromFile(alias, fname.c_str())) {
        alias_fname = fname;

        for (int i = 0; i < MAX_PIN_COUNT; i++) {
            line = alias.at(i);
            if (line.size() > 13) {
                PinAlias[i] = line.substr(13, 7);
            } else {
                PinAlias[i] = "";
            }
        }
        PinAlias[0] = "NC";
        if (show_error_msg) {
            useAlias = 1;
            SetUpdateAll(1);
        }
        Oscilloscope.UpdatePinList();
        return 1;
    }
    return 0;
}

bool CSpareParts::LoadConfig(std::string fname, const int disable_debug) {
    char name[256];
    char temp[4096];
    int x, y;
    int orient;
    std::vector<std::string> prefs;
    int newformat = 0;
    std::vector<std::string> osc_list;
    unsigned char spare_on = 0;

    pboard = PICSimLab.GetBoard();

    int created = 0;
    SpareParts.WindowCmd(PW_MAIN, NULL, PWA_WINDOWHASCREATED, NULL, &created);

    if (created != 1) {
        LoadConfigFile = fname;
        return 0;
    } else {
        LoadConfigFile = "";
    }

    for (unsigned int i = 0; i < MAX_PIN_COUNT; i++) {
        if ((i > 0) && (i <= pboard->MGetPinCount())) {
            PinNames[i] = pboard->MGetPinName(i);
        } else {
            PinNames[i] = "";
        }
    }

    int pins_count = pboard->MGetPinCount();
    if (pins_count < 0) {
        pins_count = 0;
    }
    if (pins_count > IOINIT) {
        pins_count = IOINIT;
    }
    PinsCount = (unsigned char)pins_count;
    Pins = (picpin*)pboard->MGetPinsValues();

    memset(&Pins[PinsCount], 0, sizeof(picpin) * (MAX_PIN_COUNT - PinsCount));

    for (int i = PinsCount; i < MAX_PIN_COUNT; i++) {
        Pins[i].avalue = 0;
        Pins[i].lvalue = 0;
        Pins[i].pord = 0;
        Pins[i].port = 0;
        Pins[i].value = 0;
        Pins[i].ptype = PT_DIGITAL;
        Pins[i].dir = PD_IN;
        Pins[i].ovalue = 0;
        Pins[i].oavalue = 55;
    }

    bool ret = PICSimLab.SystemCmd(PSC_FILEEXISTS, fname.c_str());

    if (ret) {
        int partsc_;
        int partsc_aup_;
        LoadFromFile(prefs, fname.c_str());

        DeleteParts();
        partsc_ = 0;
        partsc_aup_ = 0;

        if (!prefs.empty() && (prefs.at(0).find("version") != std::string::npos)) {
            newformat = 1;
        }

        for (unsigned int i = 0; i < prefs.size(); i++) {
            int nconv;
            name[0] = 0;
            temp[0] = 0;
            if (newformat) {
                nconv = sscanf(prefs.at(i).c_str(), "%255[^,],%i,%i,%i:%4095[^\r\n]", name, &x, &y, &orient, temp);
                if (nconv < 4) {
                    printf("[%10.3f] Spare parts: Invalid line \"%s\" ignored!\n", PICSimLab.GetElapsedSeconds(), prefs.at(i).c_str());
                    continue;
                }
            } else {
                nconv = sscanf(prefs.at(i).c_str(), "%255[^,],%i,%i:%4095[^\r\n]", name, &x, &y, temp);
                if (nconv < 3) {
                    printf("[%10.3f] Spare parts: Invalid line \"%s\" ignored!\n", PICSimLab.GetElapsedSeconds(), prefs.at(i).c_str());
                    continue;
                }
            }

            if (partsc_ >= MAX_PARTS) {
                printf("[%10.3f] Spare parts: Too many parts, ignoring the remaining ones!\n", PICSimLab.GetElapsedSeconds());
                break;
            }

            // typo fix
            if (!strcmp(name, "Switchs")) {
                strcpy(name, "Switches");
            } else if (!strcmp(name, "IO Virtual term")) {
                strcpy(name, "IO Virtual Term");
            } else if (!strcmp(name, "Push buttons")) {
                strcpy(name, "Push Buttons");
            } else if (!strcmp(name, "Push buttons (Analogic)")) {
                strcpy(name, "Push Buttons (Analogic)");
            }

            if (!strcmp(name, "scale")) {
                sscanf(temp, "%f", &scale);
            } else if (!strcmp(name, "useAlias")) {
                unsigned char useAlias_ = 0;
                sscanf(temp, "%hhu", &useAlias_);
                SetUseAlias(useAlias_);
                Oscilloscope.UpdatePinList();
            } else if (!strcmp(name, "version")) {
                // use planed in future
            } else if (!strcmp(name, "bgcolor")) {
                bgcolor = temp;
            } else if (!strcmp(name, "position")) {
                int w, h = 0;
                w = orient;
                sscanf(temp, "%i", &h);
                if (w > 5000)
                    w = 5000;
                if (h > 5000)
                    h = 5000;

                SpareParts.WindowCmd(PW_MAIN, NULL, PWA_SETX, std::to_string(x).c_str());
                SpareParts.WindowCmd(PW_MAIN, NULL, PWA_SETY, std::to_string(y).c_str());
                SpareParts.WindowCmd(PW_MAIN, NULL, PWA_SETWIDTH, std::to_string(w).c_str());
                SpareParts.WindowCmd(PW_MAIN, NULL, PWA_SETHEIGHT, std::to_string(h).c_str());

                SpareParts.WindowCmd(PW_MAIN, "draw1", PWA_SETWIDTH, std::to_string(w - 15).c_str());
                SpareParts.WindowCmd(PW_MAIN, "draw1", PWA_SETHEIGHT, std::to_string(h - 40).c_str());

            } else if (!strcmp(name, "boardp")) {
                int w, h = 0;
                w = orient;
                sscanf(temp, "%i", &h);
                PICSimLab.WindowCmd(PW_MAIN, NULL, PWA_SETX, std::to_string(x).c_str());
                PICSimLab.WindowCmd(PW_MAIN, NULL, PWA_SETY, std::to_string(y).c_str());
                PICSimLab.WindowCmd(PW_MAIN, NULL, PWA_WINDOWSETCWIDTH, std::to_string(w).c_str());
                PICSimLab.WindowCmd(PW_MAIN, NULL, PWA_WINDOWSETCHEIGHT, std::to_string(h).c_str());
            } else if (!strcmp(name, "spare_on")) {
                sscanf(temp, "%hhu", &spare_on);
                PICSimLab.GetBoard()->SetUseSpareParts(spare_on);

                if (spare_on) {
                    SpareParts.WindowCmd(PW_MAIN, NULL, PWA_WINDOWSHOW, NULL);
                } else {
                    SpareParts.WindowCmd(PW_MAIN, NULL, PWA_WINDOWHIDE, NULL);
                }

            } else if (!strcmp(name, "debug")) {
#ifndef NO_DEBUG
                if (disable_debug) {
                    x = 0;
                }
                PICSimLab.WindowCmd(PW_MAIN, "togglebutton1", PWA_TOGGLEBSETCHECK, std::to_string(x).c_str());
#endif
                PICSimLab.SetDebugStatus(x);
                PICSimLab.SetDebugType(y);
            } else if (!strcmp(name, "osc_on")) {
                unsigned char osc_on = 0;
                sscanf(temp, "%hhu", &osc_on);
                PICSimLab.GetBoard()->SetUseOscilloscope(osc_on);

                if (osc_on) {
                    Oscilloscope.WindowCmd(PW_MAIN, NULL, PWA_WINDOWSHOW, NULL);
                } else {
                    Oscilloscope.WindowCmd(PW_MAIN, NULL, PWA_WINDOWHIDE, NULL);
                }

            } else if (!strcmp(name, "osc_cfg")) {
                osc_list.clear();
                osc_list.push_back(prefs.at(i));
            } else if (!strcmp(name, "osc_ch1")) {
                osc_list.push_back(prefs.at(i));
            } else if (!strcmp(name, "osc_ch2")) {
                osc_list.push_back(prefs.at(i));
                Oscilloscope.ReadPreferencesList(osc_list);
            } else if ((parts[partsc_] = create_part(name, x, y, PICSimLab.GetBoard(), partsc_))) {
                printf("[%10.3f] Spare parts: parts[%02i] (%s) created \n", PICSimLab.GetElapsedSeconds(), partsc_, name);
                partsc = partsc_ + 1;

                int pfc = parts[partsc_]->ReadPreferences(temp);
                if (pfc != parts[partsc_]->PreferencesNumberFields()) {
                    char stemp[512];
                    snprintf(stemp, sizeof(stemp),
                             " parts[%02i] (%s) Error reading preferences! Readed(%i) != Expected(%i)", partsc_, name,
                             pfc, parts[partsc_]->PreferencesNumberFields());
                    PICSimLab.RegisterError("Spare parts", stemp);
                }

                if (newformat) {
                    parts[partsc_]->SetOrientation(orient);
                    parts[partsc_]->SetScale(scale);
                    parts[partsc_]->SetUpdate(1);
                    parts[partsc_]->Reset();
                }
                partsc_++;
            } else {
                char temp_[512];
                snprintf(temp_, 512, "Error loading part: %s \n", name);
                PICSimLab.RegisterError("Spare parts", temp_);
            }
        }
        partsc = partsc_;
        partsc_aup = partsc_aup_;
    }

    if (spare_on) {
        msleep(BASETIMER);
        PICSimLab.GetBoard()->Reset();
    }

    return ret;
}

void CSpareParts::DeletePart(const unsigned int partn) {
    if ((unsigned int)partn >= partsc) {
        return;
    }

    int partsc_ = partsc;
    partsc = 0;  // disable draw process
    partsc_aup = 0;

    delete parts[partn];

    for (int i = partn; i < partsc_ - 1; i++) {
        parts[i] = parts[i + 1];
        parts[i]->SetId(i);
    }
    partsc_--;
    parts[partsc_] = NULL;

    partsc = partsc_;

    CanvasCmd({.partn = partn, .cmd = CC_DELETE});
}

void CSpareParts::PreProcess(void) {
    unsigned int i;

    memset(pullup_bus, 0, PinsCount);

    partsc_aup = 0;
    for (i = 0; i < partsc; i++) {
        parts[i]->PreProcess();
        if (parts[i]->GetAlwaysUpdate()) {
            parts_aup[partsc_aup] = parts[i];
            partsc_aup++;
        }
    }

    pullup_bus_count = 0;
    for (i = 0; i < PinsCount; i++) {
        if (pullup_bus[i] > 0)  // need register bus
        {
            pullup_bus_ptr[pullup_bus_count] = i;
            pullup_bus_count++;
        }
        pullup_bus[i] = 0;
    }
}

void CSpareParts::Process(void) {
    unsigned int i;

    if (ioupdated) {
        for (i = 0; i < pullup_bus_count; i++) {
            pullup_bus[pullup_bus_ptr[i]] = 1;
        }
        for (i = 0; i < partsc; i++) {
            parts[i]->Process();
        }
        for (i = 0; i < pullup_bus_count; i++) {
            SetPin(pullup_bus_ptr[i] + 1, pullup_bus[pullup_bus_ptr[i]]);
        }
    } else {
        for (i = 0; i < partsc_aup; i++) {
            parts_aup[i]->Process();
        }
    }
}

void CSpareParts::PostProcess(void) {
    for (unsigned int i = 0; i < partsc; i++) {
        parts[i]->PostProcess();
    }
}

void CSpareParts::Reset(void) {
    Pins = (picpin*)pboard->MGetPinsValues();
    for (unsigned int i = 0; i < GetCount(); i++) {
        parts[i]->Reset();
        parts[i]->SetUpdate(1);
    }
}

void CSpareParts::ReadPreferences(char* name, char* value) {
    if (!strcmp(name, "spare_position")) {
        int x = 0, y = 0, w = 0, h = 0;
        if (sscanf(value, "%i,%i,%i,%i", &x, &y, &w, &h) == 4) {
            if (w > 5000)
                w = 5000;
            if (h > 5000)
                h = 5000;
            if (w < 0)
                w = 0;
            if (h < 0)
                h = 0;

            SpareParts.WindowCmd(PW_MAIN, NULL, PWA_SETX, std::to_string(x).c_str());
            SpareParts.WindowCmd(PW_MAIN, NULL, PWA_SETY, std::to_string(y).c_str());
            SpareParts.WindowCmd(PW_MAIN, NULL, PWA_SETWIDTH, std::to_string(w).c_str());
            SpareParts.WindowCmd(PW_MAIN, NULL, PWA_SETHEIGHT, std::to_string(h).c_str());

            SpareParts.WindowCmd(PW_MAIN, "draw1", PWA_SETWIDTH, std::to_string(w - 15).c_str());
            SpareParts.WindowCmd(PW_MAIN, "draw1", PWA_SETHEIGHT, std::to_string(h - 40).c_str());
        } else {
            printf("[%10.3f] Spare parts: Invalid spare_position \"%s\" ignored!\n", PICSimLab.GetElapsedSeconds(), value);
        }
    }
}

void CSpareParts::WritePreferences(void) {
    // PICSimLab.SavePrefs("spare_position", std::to_string(Window->GetX()) + "," + std::to_string(Window->GetY()) + ","
    // +
    //                                               std::to_string(Window->GetWidth()) + "," +
    //                                               std::to_string(Window->GetHeight()));
}

bool CSpareParts::SaveConfig(std::string fname) {
    char temp[4096];

    std::vector<std::string> prefs;

    // if (Window->GetWin() == NULL)
    //     return 0;

    prefs.clear();

    snprintf(temp, 4096, "version,0,0,0:%s", _VERSION_);
    prefs.push_back(temp);
    snprintf(temp, 4096, "scale,0,0,0:%f", scale);
    prefs.push_back(temp);

    int x, y, w, h;

    SpareParts.WindowCmd(PW_MAIN, NULL, PWA_GETX, NULL, &x);
    SpareParts.WindowCmd(PW_MAIN, NULL, PWA_GETY, NULL, &y);
    SpareParts.WindowCmd(PW_MAIN, NULL, PWA_GETWIDTH, NULL, &w);
    SpareParts.WindowCmd(PW_MAIN, NULL, PWA_GETHEIGHT, NULL, &h);

    snprintf(temp, 4096, "position,%i,%i,%i:%i", x, y, w, h);
    prefs.push_back(temp);

    PICSimLab.WindowCmd(PW_MAIN, NULL, PWA_GETX, NULL, &x);
    PICSimLab.WindowCmd(PW_MAIN, NULL, PWA_GETY, NULL, &y);
    PICSimLab.WindowCmd(PW_MAIN, NULL, PWA_WINDOWGETCWIDTH, NULL, &w);
    PICSimLab.WindowCmd(PW_MAIN, NULL, PWA_WINDOWGETCHEIGHT, NULL, &h);

    snprintf(temp, 4096, "boardp,%i,%i,%i:%i", x, y, w, h);
    prefs.push_back(temp);

    snprintf(temp, 4096, "spare_on,0,0,0:%i", PICSimLab.GetBoard()->GetUseSpareParts());
    prefs.push_back(temp);
    snprintf(temp, 4096, "osc_on,0,0,0:%i", PICSimLab.GetBoard()->GetUseOscilloscope());
    prefs.push_back(temp);
    snprintf(temp, 4096, "useAlias,0,0,0:%i", GetUseAlias());
    prefs.push_back(temp);
    snprintf(temp, 4096, "debug,%i,%i,0:", PICSimLab.GetDebugStatus(), PICSimLab.GetDebugType());
    prefs.push_back(temp);
    snprintf(temp, 4096, "bgcolor,0,0,0:%s", bgcolor.c_str());
    prefs.push_back(temp);

    std::vector<std::string> osc_list = Oscilloscope.WritePreferencesList();
    for (unsigned int ol = 0; ol < osc_list.size(); ol++) {
        prefs.push_back(osc_list.at(ol));
    }

    for (unsigned int i = 0; i < GetCount(); i++) {
        snprintf(temp, 4096, "%s,%i,%i,%i:%s", GetPart(i)->GetName().c_str(), GetPart(i)->GetX(), GetPart(i)->GetY(),
                 GetPart(i)->GetOrientation(), GetPart(i)->WritePreferences().c_str());
        prefs.push_back(temp);
    }

    return SaveToFile(prefs, fname.c_str());
}

void CSpareParts::Setfdtype(int value) {
    fdtype = value;
    char buff[512];
    WindowCmd(PW_MAIN, "filedialog1", PWA_FILEDIALOGGETFNAME, NULL, buff);
    oldfname = buff;
}

void CSpareParts::SetfdOldFilename(const std::string ofn) {
    oldfname = ofn;
}

int CSpareParts::CanvasCmd(const CanvasCmd_t cmd) {
    if (SpareParts.OnCanvasCmd) {
        return (*SpareParts.OnCanvasCmd)(cmd);
    }
    return -1;
}

int CSpareParts::WPropCmd(const char* ControlName, const PICSimLabWindowAction action, const char* Value,
                          void* ReturnBuff) {
    if (SpareParts.OnWindowCmd) {
        return (*SpareParts.OnWindowCmd)(PW_WPROP, ControlName, action, Value, ReturnBuff);
    } else {
        printf("[%10.3f] Error: CSpareParts::WindowCmd missing !\n", PICSimLab.GetElapsedSeconds());
    }
    return -1;
}

int CSpareParts::WindowCmd(const int id, const char* ControlName, const PICSimLabWindowAction action, const char* Value,
                           void* ReturnBuff) {
    if (SpareParts.OnWindowCmd) {
        return (*SpareParts.OnWindowCmd)(id, ControlName, action, Value, ReturnBuff);
    } else {
        printf("[%10.3f] Error: CSpareParts::WindowCmd missing !\n", PICSimLab.GetElapsedSeconds());
    }
    return -1;
}
