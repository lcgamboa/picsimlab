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

// Spare parts

#include "picsimlab5.h"
#include "picsimlab1.h"
#include "picsimlab2.h"
#include "picsimlab4.h"
#include "picsimlab5_d.cpp"

#include "lib/oscilloscope.h"
#include "lib/picsimlab.h"
#include "lib/spareparts.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

CPWindow5 Window5;

// Implementation

CPWindow5::~CPWindow5(void) {
    delete Windows[PW_WPROP];
}

static void Setfdtype(int value) {}

void CPWindow5::_EvOnShow(CControl* control) {
    if (Visible) {
        need_resize = 0;
        timer1.SetRunState(1);
        SpareParts.SetUpdateAll(1);
    }
}

void CPWindow5::menu1_EvMenuActive(CControl* control) {
    PartToCreate = ((CItemMenu*)control)->GetText().utf8_str();

    if (SpareParts.GetCount() < MAX_PARTS) {
        part* Part = SpareParts.AddPart((const char*)PartToCreate.c_str(), 50 - offsetx, 50 - offsety);
        _EvOnShow(control);
        PartToCreate = "";
        PartToMove = Part->GetId();
        lxSetCursor(lxCursor(lxCURSOR_SIZENWSE));
        mdx = -10 - offsetx;
        mdy = -10 - offsety;
    }
}

void CPWindow5::_EvOnCreate(CControl* control) {
    for (int i = 0; i < NUM_PARTS; i++) {
        MParts[i].SetFOwner(this);
        MParts[i].SetName(lxString::FromUTF8(parts_list[i].name));
        MParts[i].SetText(lxString::FromUTF8(parts_list[i].name));
        MParts[i].EvMenuActive = EVMENUACTIVE & CPWindow5::menu1_EvMenuActive;

        if (!strcmp(parts_list[i].menu, "Input")) {
            menu1_Inputs.CreateChild(&MParts[i]);
        } else if (!strcmp(parts_list[i].menu, "Output")) {
            menu1_Outputs.CreateChild(&MParts[i]);
        } else if (!strcmp(parts_list[i].menu, "Virtual")) {
            menu1_Virtual.CreateChild(&MParts[i]);
        } else {
            menu1_Others.CreateChild(&MParts[i]);
        }
    }

    SetTitle(((PICSimLab.GetInstanceNumber() > 0)
                  ? lxString::FromUTF8("PICSimLab[" + std::to_string(PICSimLab.GetInstanceNumber()) + "] - ")
                  : lxT("PICSimLab - ")) +
             lxString::FromUTF8("Spare parts"));

    if (SpareParts.GetLoadConfigFile().length() > 0)
        SpareParts.LoadConfig(SpareParts.GetLoadConfigFile());

    timer1.SetRunState(0);
    SpareParts.SetUpdateAll(1);
}

void CPWindow5::draw1_EvMouseButtonPress(CControl* control, unsigned int button, unsigned int x, unsigned int y,
                                         unsigned int state) {
    x = x / SpareParts.GetScale();
    y = y / SpareParts.GetScale();

    for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
        if (SpareParts.GetPart(i)->PointInside((int)(x - offsetx), (int)(y - offsety))) {
            SpareParts.GetPart(i)->EvMouseButtonPress(button, (x - offsetx) - SpareParts.GetPart(i)->GetX(),
                                                      (y - offsety) - SpareParts.GetPart(i)->GetY(), state);
            if (button == 3) {
                PartSelected = i;
                pmenu2.SetX(x * SpareParts.GetScale());
                pmenu2.SetY(y * SpareParts.GetScale());
#if defined(__WXGTK__) || defined(__WXMSW__)
                SetPopupMenu(&pmenu2);
#else
                draw1.SetPopupMenu(&pmenu2);
#endif
            }
            return;
        }
    }

    if (button == 1) {
        lxSetCursor(lxCursor(lxCURSOR_SIZENWSE));
        mouse_scroll = 1;
        mdx = x;
        mdy = y;
    } else if (button == 3) {
        offsetx = 0;
        offsety = 0;
        update_all = 1;
    }
}

void CPWindow5::draw1_EvMouseButtonRelease(CControl* control, unsigned int button, unsigned int x, unsigned int y,
                                           unsigned int state) {
    x = x / SpareParts.GetScale();
    y = y / SpareParts.GetScale();

    PartToMove = -1;

    mouse_scroll = 0;

    lxSetCursor(lxCursor(lxCURSOR_ARROW));
    mdx = 0;
    mdy = 0;

    for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
        if (SpareParts.GetPart(i)->PointInside(x - offsetx, y - offsety)) {
            SpareParts.GetPart(i)->EvMouseButtonRelease(button, (x - offsetx) - SpareParts.GetPart(i)->GetX(),
                                                        (y - offsety) - SpareParts.GetPart(i)->GetY(), state);
            return;
        }
    }
}

void CPWindow5::pmenu2_Properties_EvMenuActive(CControl* control) {
    int itemc = SpareParts.GetPart(PartSelected)->GetPCWCount();
    if (itemc) {
        const PCWProp* items = SpareParts.GetPart(PartSelected)->GetPCWProperties();
        Windows[PW_WPROP]->SetName(lxT("window1"));  // must be the same as in xml
        Application->ACreateWindow(Windows[PW_WPROP]);
        Windows[PW_WPROP]->HideExclusive();
        Windows[PW_WPROP]->DestroyChilds();
        Windows[PW_WPROP]->SetTitle(lxString::FromUTF8(SpareParts.GetPart(PartSelected)->GetName()) + lxT(" [id=") +
                                    lxString::FromUTF8(std::to_string(SpareParts.GetPart(PartSelected)->GetId())) +
                                    lxT("]"));
        Windows[PW_WPROP]->SetWidth(370);
        Windows[PW_WPROP]->SetX(GetX() +
                                ((SpareParts.GetPart(PartSelected)->GetX() + offsetx) * SpareParts.GetScale()));
        Windows[PW_WPROP]->SetY(GetY() +
                                ((SpareParts.GetPart(PartSelected)->GetY() + offsety) * SpareParts.GetScale()));

        CLabel* label;
        CCombo* combo;
        CSpind* spind;
        CSpin* spin;
        CText* text;
        CEdit* edit;

        char name[20];
        int y = 32;
        int x = 54;
        int dual = (itemc > 15) ? itemc / 2 : itemc * 2;
        for (int i = 0; i < itemc; i++) {
            switch (items[i].pcw_type) {
                case PCW_COMBO:
                    snprintf(name, sizeof(name), "label%i", i + 1);
                    label = new CLabel;
                    label->SetName(lxString::FromUTF8(name));
                    label->SetFOwner(Windows[PW_WPROP]);
                    label->SetText(lxString::FromUTF8(items[i].label));
                    label->SetWidth(60);
                    label->SetHeight(20);
                    label->SetX(x);
                    label->SetY(y + 3);
                    Windows[PW_WPROP]->CreateChild(label);

                    snprintf(name, sizeof(name), "combo%i", i + 1);
                    combo = new CCombo;
                    combo->SetName(lxString::FromUTF8(name));
                    combo->SetFOwner(Windows[PW_WPROP]);
                    combo->SetWidth(200);
                    combo->SetHeight(26);
                    combo->SetX(x + 68);
                    combo->SetY(y);
                    Windows[PW_WPROP]->CreateChild(combo);
                    break;
                case PCW_LABEL: {
                    char lb[21];
                    strncpy(lb, items[i].label, 20);
                    lb[19] = 0;
                    char* saveptr = NULL;
                    char* lb1 = strtok_r(lb, ",\n", &saveptr);
                    char* lb2 = strtok_r(NULL, ",\n", &saveptr);

                    snprintf(name, sizeof(name), "label%i", i + 1);
                    label = new CLabel;
                    label->SetName(lxString::FromUTF8(name));
                    label->SetFOwner(Windows[PW_WPROP]);
                    label->SetText(lxString::FromUTF8(lb1));
                    label->SetWidth(60);
                    label->SetHeight(20);
                    label->SetX(x);
                    label->SetY(y + 3);
                    Windows[PW_WPROP]->CreateChild(label);

                    snprintf(name, sizeof(name), "label_%i", i + 1);
                    label = new CLabel;
                    label->SetName(lxString::FromUTF8(name));
                    label->SetFOwner(Windows[PW_WPROP]);
                    label->SetText(lxString::FromUTF8(lb2));
                    label->SetWidth(200);
                    label->SetHeight(20);
                    label->SetX(x + 76);
                    label->SetY(y + 3);
                    Windows[PW_WPROP]->CreateChild(label);
                } break;
                case PCW_SPIND:
                    snprintf(name, sizeof(name), "label%i", i + 1);
                    label = new CLabel;
                    label->SetName(lxString::FromUTF8(name));
                    label->SetFOwner(Windows[PW_WPROP]);
                    label->SetText(lxString::FromUTF8(items[i].label));
                    label->SetWidth(60);
                    label->SetHeight(20);
                    label->SetX(x);
                    label->SetY(y + 3);
                    Windows[PW_WPROP]->CreateChild(label);

                    snprintf(name, sizeof(name), "spind%i", i + 1);
                    spind = new CSpind;
                    spind->SetName(lxString::FromUTF8(name));
                    spind->SetFOwner(Windows[PW_WPROP]);
                    spind->SetWidth(200);
                    spind->SetHeight(30);
                    spind->SetX(x + 68);
                    spind->SetY(y);
                    Windows[PW_WPROP]->CreateChild(spind);
                    break;
                case PCW_SPIN:
                    snprintf(name, sizeof(name), "label%i", i + 1);
                    label = new CLabel;
                    label->SetName(lxString::FromUTF8(name));
                    label->SetFOwner(Windows[PW_WPROP]);
                    label->SetText(lxString::FromUTF8(items[i].label));
                    label->SetWidth(60);
                    label->SetHeight(20);
                    label->SetX(x);
                    label->SetY(y + 3);
                    Windows[PW_WPROP]->CreateChild(label);

                    snprintf(name, sizeof(name), "spin%i", i + 1);
                    spin = new CSpin;
                    spin->SetName(lxString::FromUTF8(name));
                    spin->SetFOwner(Windows[PW_WPROP]);
                    spin->SetWidth(200);
                    spin->SetHeight(30);
                    spin->SetX(x + 68);
                    spin->SetY(y);
                    Windows[PW_WPROP]->CreateChild(spin);
                    break;
                case PCW_EDIT:
                    snprintf(name, sizeof(name), "label%i", i + 1);
                    label = new CLabel;
                    label->SetName(lxString::FromUTF8(name));
                    label->SetFOwner(Windows[PW_WPROP]);
                    label->SetText(lxString::FromUTF8(items[i].label));
                    label->SetWidth(60);
                    label->SetHeight(20);
                    label->SetX(x);
                    label->SetY(y + 3);
                    Windows[PW_WPROP]->CreateChild(label);

                    snprintf(name, sizeof(name), "edit%i", i + 1);
                    edit = new CEdit;
                    edit->SetName(lxString::FromUTF8(name));
                    edit->SetFOwner(Windows[PW_WPROP]);
                    edit->SetWidth(200);
                    edit->SetHeight(26);
                    edit->SetX(x + 68);
                    edit->SetY(y);
                    Windows[PW_WPROP]->CreateChild(edit);
                    break;
                case PCW_TEXT:
                    snprintf(name, sizeof(name), "text%i", i + 1);
                    text = new CText;
                    text->SetName(lxString::FromUTF8(name));
                    text->SetFOwner(Windows[PW_WPROP]);
                    text->SetWidth(340);
                    text->SetHeight(128);
                    text->SetX(x - 44);
                    text->SetY(y);
                    Windows[PW_WPROP]->CreateChild(text);
                    y += 110;
                    break;
                case PCW_DCOMBO:
                    snprintf(name, sizeof(name), "label%i", i + 1);
                    label = new CLabel;
                    label->SetName(lxString::FromUTF8(name));
                    label->SetFOwner(Windows[PW_WPROP]);
                    label->SetText(lxString::FromUTF8(items[i].label));
                    label->SetWidth(60);
                    label->SetHeight(20);
                    label->SetX(x);
                    label->SetY(y + 3);
                    Windows[PW_WPROP]->CreateChild(label);

                    snprintf(name, sizeof(name), "combo%i", i + 1);
                    combo = new CCombo;
                    combo->SetName(lxString::FromUTF8(name));
                    combo->SetFOwner(Windows[PW_WPROP]);
                    combo->SetWidth(200);
                    combo->SetHeight(26);
                    combo->SetX(x + 68);
                    combo->SetY(y);
                    Windows[PW_WPROP]->CreateChild(combo);

                    snprintf(name, sizeof(name), "combo_%i", i + 1);
                    combo = new CCombo;
                    combo->SetName(lxString::FromUTF8(name));
                    combo->SetFOwner(Windows[PW_WPROP]);
                    combo->SetWidth(150);
                    combo->SetHeight(26);
                    combo->SetX(x + 278);
                    combo->SetY(y);
                    Windows[PW_WPROP]->CreateChild(combo);

                    Windows[PW_WPROP]->SetWidth(540);
                    break;
                default:
                    printf("PICSimLab: Unknown PCW type number %i\n", items[i].pcw_type);
                    exit(-1);
                    break;
            }
            y += 32;

            if (i + 1 >= dual) {
                dual = 2 * itemc;
                y = 32;
                x = 54 + 370;
                Windows[PW_WPROP]->SetWidth(370 * 2);
            }
        }

        CButton* button;
        button = new CButton;
        button->SetName(lxT("button1"));
        button->SetFOwner(Windows[PW_WPROP]);
        button->SetText(lxT("Ok"));
        button->SetWidth(65);
        button->SetHeight(28);
        button->SetX((Windows[PW_WPROP]->GetWidth() / 2) - 75);
        button->SetY(y + 32);
        button->SetTag(1);
        button->EvMouseButtonRelease = EVMOUSEBUTTONRELEASE & CPWindow5::PropButtonRelease;
        Windows[PW_WPROP]->CreateChild(button);

        button = new CButton;
        button->SetName(lxT("button2"));
        button->SetFOwner(Windows[PW_WPROP]);
        button->SetText(lxT("Cancel"));
        button->SetWidth(65);
        button->SetHeight(28);
        button->SetX((Windows[PW_WPROP]->GetWidth() / 2) + 10);
        button->SetY(y + 32);
        button->EvMouseButtonRelease = EVMOUSEBUTTONRELEASE & CPWindow5::PropButtonRelease;
        Windows[PW_WPROP]->CreateChild(button);

        Windows[PW_WPROP]->SetHeight(y + 130);

        SpareParts.GetPart(PartSelected)->ConfigurePropertiesWindow();

        Windows[PW_WPROP]->Draw();
        Windows[PW_WPROP]->ShowExclusive();
    } else {
        std::string fname =
            PICSimLab.GetSharePath() + "parts/" + SpareParts.GetPart(PartSelected)->GetPropertiesWindowFile();

        if (lxFileExists(lxString::FromUTF8(fname))) {
            CButton* button;
            Windows[PW_WPROP]->SetName(lxT("window1"));  // must be the same as in xml
            Application->ACreateWindow(Windows[PW_WPROP]);
            Windows[PW_WPROP]->DestroyChilds();
            if (Windows[PW_WPROP]->LoadXMLContextAndCreateChilds(lxString::FromUTF8(fname))) {
                // Windows[WPROP]->SetCanDestroy (false);

                SpareParts.GetPart(PartSelected)->ConfigurePropertiesWindow();

                button = (CButton*)Windows[PW_WPROP]->GetChildByName(lxT("button1"));
                if (button) {
                    button->EvMouseButtonRelease = EVMOUSEBUTTONRELEASE & CPWindow5::PropButtonRelease;
                    button->SetTag(1);
                }

                button = (CButton*)Windows[PW_WPROP]->GetChildByName(lxT("button2"));
                if (button) {
                    button->EvMouseButtonRelease = EVMOUSEBUTTONRELEASE & CPWindow5::PropButtonRelease;
                }

                Windows[PW_WPROP]->SetX(SpareParts.GetPart(PartSelected)->GetX() + GetX() - offsetx);
                Windows[PW_WPROP]->SetY(SpareParts.GetPart(PartSelected)->GetY() + GetY() - offsety);

                Windows[PW_WPROP]->Draw();
                Windows[PW_WPROP]->ShowExclusive();
            }

        } else {
            PICSimLab.RegisterError("PICSimLab",
                                    SpareParts.GetPart(PartSelected)->GetName() + ": File not found! \n" + fname);
        }
    }
}

void CPWindow5::PropClose(int tag) {
    if (tag) {
        SpareParts.GetPart(PartSelected)->ReadPropertiesWindow();
    }
    Windows[PW_WPROP]->HideExclusive();
    // Windows[WPROP]->SetCanDestroy (true);
    Windows[PW_WPROP]->WDestroy();
    update_all = 1;
}

void CPWindow5::PropButtonRelease(CControl* control, unsigned int button, unsigned int x, unsigned int y,
                                  unsigned int state) {
    switch (control->GetTag()) {
        case 0:
        case 1:
            Window5.PropClose(control->GetTag());
            break;
        default:  // browse filedialog
            Window5.filedialog1.SetType(lxFD_OPEN | lxFD_CHANGE_DIR);
            Window5.filedialog1.SetFilter(lxT("All Files (*.*)|*.*"));
            Setfdtype(control->GetTag() - 2);
            Window5.filedialog1.Run();
            break;
    }
}

void CPWindow5::PropComboChange(CCombo* control) {
    Window5.Windows[PW_WPROP]->HideExclusive();
    Window5.Windows[PW_WPROP]->WDestroy();

    SpareParts.GetPart(Window5.PartSelected)
        ->ComboChange(control->GetName().utf8_str(), (const char*)control->GetText().utf8_str());

    Window5.pmenu2_Properties_EvMenuActive(this);
}

void CPWindow5::PropSpinChange(CSpin* control) {
    SpareParts.GetPart(Window5.PartSelected)->SpinChange(control->GetName().utf8_str(), control->GetValue());
}

void CPWindow5::PartButtonEvent(CControl* control, unsigned int button, unsigned int x, unsigned int y,
                                unsigned int state) {
    if (control->GetTag() < (unsigned int)SpareParts.GetCount()) {
        SpareParts.GetPart(control->GetTag())->ButtonEvent(control->GetName().utf8_str(), button, x, y, state);
    }
}

void CPWindow5::PartKeyEvent(CControl* control, unsigned int keysym, unsigned int ukeysym, unsigned int state) {
    if (control->GetTag() < (unsigned int)SpareParts.GetCount()) {
        SpareParts.GetPart(control->GetTag())->KeyEvent(control->GetName().utf8_str(), keysym, ukeysym, state);
    }
}

void CPWindow5::PartEvent(CControl* control) {
    if (control->GetTag() < (unsigned int)SpareParts.GetCount()) {
        SpareParts.GetPart(control->GetTag())->Event(control->GetName().utf8_str());
    }
}

void CPWindow5::timer1_EvOnTime(CControl* control) {
    static int tc = 0;
    int update = 0;

    if ((need_resize == 1) || SpareParts.GetUpdateAll()) {
        int w = GetClientWidth() - 10;
        int h = GetClientHeight() - 10;
        draw1.SetWidth((w > 0) ? w : 1);
        draw1.SetHeight((h > 0) ? h : 1);
        Oscilloscope.UpdatePinList();
        update_all = 1;
    }

    need_resize++;

    for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
        SpareParts.GetPart(i)->Draw();
        if (SpareParts.GetPart(i)->GetUpdate())
            update++;
    }

    if (update_all) {
        SpareParts.SetUpdateAll(1);
        update = 1;
        SpareParts.SetUpdateAll(0);
    }

    // printf ("part update %i\n", update);

    if (update) {
        draw1.Canvas.Init(1.0, 1.0);
        draw1.Canvas.SetFontWeight(lxFONTWEIGHT_BOLD);

        if (update_all) {
            draw1.Canvas.SetFgColor(lxColor(lxString::FromUTF8(SpareParts.GetBGColor())));
            draw1.Canvas.SetBgColor(lxColor(lxString::FromUTF8(SpareParts.GetBGColor())));
            draw1.Canvas.Rectangle(1, 0, 0, draw1.GetWidth(), draw1.GetHeight());
            update_all = 0;
        }

        for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
            if (SpareParts.GetPart(i)->GetUpdate()) {
                draw1.Canvas.PutBitmap(Bitmaps[SpareParts.GetPart(i)->GetBitmap()],
                                       (SpareParts.GetPart(i)->GetX() + offsetx) * SpareParts.GetScale(),
                                       (SpareParts.GetPart(i)->GetY() + offsety) * SpareParts.GetScale());
            }
        }

        draw1.Canvas.End();
        draw1.Update();
        statusbar1.Draw();
    }
#ifndef _WIN_
    Draw();
#endif
    tc++;

    if (tc > 3) {
        tc = 0;
        char field[100];
        snprintf(field, 100, "Use Alias: %s", (SpareParts.GetUseAlias() == 1) ? "On" : "Off");
        statusbar1.SetField(0, lxString::FromUTF8(field));

        snprintf(field, 100, "Scale: %3.1f", SpareParts.GetScale());
        statusbar1.SetField(1, lxString::FromUTF8(field));

        snprintf(field, 100, "Offset: %3i %3i", offsetx, offsety);
        statusbar1.SetField(2, lxString::FromUTF8(field));
    }
}

void CPWindow5::draw1_EvMouseWheel(CControl* control, const int rotation) {
    if (rotation > 0) {
        menu1_Edit_Zoomin_EvMenuActive(this);
    } else {
        menu1_Edit_Zoomout_EvMenuActive(this);
    }
}

void CPWindow5::draw1_EvMouseMove(CControl* control, unsigned int button, unsigned int x, unsigned int y,
                                  unsigned int state) {
    x = x / SpareParts.GetScale();
    y = y / SpareParts.GetScale();

    if (mouse_scroll) {
        offsetx -= mdx - x;
        offsety -= mdy - y;
        mdx = x;
        mdy = y;
        update_all = 1;
    } else if (PartToMove >= 0) {
        if ((mdx == 0) && (mdy == 0)) {
            mdx = SpareParts.GetPart(PartToMove)->GetX() - x;
            mdy = SpareParts.GetPart(PartToMove)->GetY() - y;
        }

        SpareParts.GetPart(PartToMove)->SetX(x + mdx);
        SpareParts.GetPart(PartToMove)->SetY(y + mdy);
        update_all = 1;
    } else {
        for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
            if (SpareParts.GetPart(i)->PointInside(x - offsetx, y - offsety)) {
                SpareParts.GetPart(i)->EvMouseMove(button, (x - offsetx) - SpareParts.GetPart(i)->GetX(),
                                                   (y - offsety) - SpareParts.GetPart(i)->GetY(), state);
                return;
            }
        }
    }
}

void CPWindow5::draw1_EvKeyboardPress(CControl* control, const unsigned int key, const unsigned int hkey,
                                      const unsigned int mask) {
    switch (key) {
        case 'P':
        case 'p':
            SpareParts.SetUseAlias(!SpareParts.GetUseAlias());
            update_all = 1;
            Oscilloscope.UpdatePinList();
            break;
        case '=':  //+
            menu1_Edit_Zoomin_EvMenuActive(this);
            break;
        case '-':
            menu1_Edit_Zoomout_EvMenuActive(this);
            break;
        case LXK_UP:
            offsety += 10;
            update_all = 1;
            break;
        case LXK_DOWN:
            offsety -= 10;
            update_all = 1;
            break;
        case LXK_LEFT:
            offsetx += 10;
            update_all = 1;
            break;
        case LXK_RIGHT:
            offsetx -= 10;
            update_all = 1;
            break;
        default:
            for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
                SpareParts.GetPart(i)->EvKeyPress(key, mask);
            }
            break;
    }
}

void CPWindow5::draw1_EvKeyboardRelease(CControl* control, const unsigned int key, const unsigned int hkey,
                                        const unsigned int mask) {
    for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
        SpareParts.GetPart(i)->EvKeyRelease(key, mask);
    }
}

void CPWindow5::DeleteParts(void) {
    SpareParts.SetScale(1.0);
    if (Window4.GetVisible()) {
        Oscilloscope.UpdatePinList();
    }
    // delete previous parts
    SpareParts.DeleteParts();
}

void CPWindow5::menu1_File_Newconfiguration_EvMenuActive(CControl* control) {
    if (SpareParts.GetCount() > 0) {
#ifndef __EMSCRIPTEN__
        if (Dialog_sz(lxT("Save current configuration?"), 400, 200)) {
            menu1_File_Saveconfiguration_EvMenuActive(control);
        }
#endif
        DeleteParts();
        update_all = 1;
    }
}

void CPWindow5::menu1_File_Saveconfiguration_EvMenuActive(CControl* control) {
    filedialog1.SetType(lxFD_SAVE | lxFD_CHANGE_DIR);
    SpareParts.Setfdtype(-1);
#ifdef __EMSCRIPTEN__
    filedialog1.SetDir("/tmp/");
    filedialog1.SetFileName("untitled.pcf");
    filedialog1_EvOnClose(1);
#else
    SpareParts.Setfdtype(-1);
    filedialog1.SetFileName(lxString::FromUTF8(SpareParts.GetOldFilename()));
    filedialog1.SetFilter(lxT("PICSimLab Config. (*.pcf)|*.pcf"));
    filedialog1.Run();
#endif
}

void CPWindow5::menu1_File_Loadconfiguration_EvMenuActive(CControl* control) {
#ifdef __EMSCRIPTEN__
    EM_ASM_({ toggle_load_panel(); });
#else
    filedialog1.SetType(lxFD_OPEN | lxFD_CHANGE_DIR);
    SpareParts.Setfdtype(-1);
    filedialog1.SetFileName(lxString::FromUTF8(SpareParts.GetOldFilename()));
    filedialog1.SetFilter(lxT("PICSimLab Config. (*.pcf)|*.pcf"));
    filedialog1.Run();
#endif
}

void CPWindow5::menu1_File_Savepinalias_EvMenuActive(CControl* control) {
    filedialog1.SetType(lxFD_SAVE | lxFD_CHANGE_DIR);
    SpareParts.Setfdtype(-1);
#ifdef __EMSCRIPTEN__
    filedialog1.SetDir("/tmp/");
    filedialog1.SetFileName("untitled.ppa");
    filedialog1_EvOnClose(1);
#else
    SpareParts.Setfdtype(-2);
    filedialog1.SetFileName(lxString::FromUTF8(SpareParts.GetOldFilename()));
    filedialog1.SetFilter(lxT("PICSimLab Pin Alias. (*.ppa)|*.ppa"));
    filedialog1.Run();
#endif
}

void CPWindow5::menu1_File_Loadpinalias_EvMenuActive(CControl* control) {
#ifdef __EMSCRIPTEN__
    EM_ASM_({ toggle_load_panel(); });
#else
    filedialog1.SetType(lxFD_OPEN | lxFD_CHANGE_DIR);
    SpareParts.Setfdtype(-2);
    filedialog1.SetFileName(lxString::FromUTF8(SpareParts.GetOldFilename()));
    filedialog1.SetFilter(lxT("PICSimLab Pin Alias. (*.ppa)|*.ppa"));
    filedialog1.Run();
#endif
}

void CPWindow5::menu1_Edit_Clearpinalias_EvMenuActive(CControl* control) {
    SpareParts.ClearPinAlias();
    update_all = 1;
}

void CPWindow5::menu1_Edit_Togglepinalias_EvMenuActive(CControl* control) {
    SpareParts.SetUseAlias(!SpareParts.GetUseAlias());
    update_all = 1;
    Oscilloscope.UpdatePinList();
}

void CPWindow5::menu1_Edit_Editpinalias_EvMenuActive(CControl* control) {
    std::string alias_fname = SpareParts.GetAliasFname();
    if (PICSimLab.SystemCmd(PSC_FILEEXISTS, alias_fname.c_str())) {
        SpareParts.SavePinAlias(alias_fname.c_str());
#ifdef _WIN_
        lxExecute(lxString::FromUTF8("notepad.exe " + alias_fname));
#else
        lxExecute(lxString::FromUTF8("gedit " + alias_fname), lxEXEC_MAKE_GROUP_LEADER);
#endif
    } else {
        Message_sz(lxT("Pin alias file don't exist!"), 400, 200);
    }
}

void CPWindow5::menu1_Edit_Reloadpinalias_EvMenuActive(CControl* control) {
    SpareParts.LoadPinAlias(SpareParts.GetAliasFname());
    update_all = 1;
}

void CPWindow5::menu1_Edit_Zoomin_EvMenuActive(CControl* control) {
    SpareParts.SetScale(SpareParts.GetScale() + 0.1);
    if (SpareParts.GetScale() > 2)
        SpareParts.SetScale(2);

    SpareParts.SetScale(trunc(SpareParts.GetScale() * 10) / 10.0);

    for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
        SpareParts.GetPart(i)->SetScale(SpareParts.GetScale());
    }
    update_all = 1;
}

void CPWindow5::menu1_Edit_Zoomout_EvMenuActive(CControl* control) {
    SpareParts.SetScale(SpareParts.GetScale() - 0.1);
    if (SpareParts.GetScale() < 0.1)
        SpareParts.SetScale(0.1);

    SpareParts.SetScale(trunc(SpareParts.GetScale() * 10) / 10.0);

    for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
        SpareParts.GetPart(i)->SetScale(SpareParts.GetScale());
    }
    update_all = 1;
}

void CPWindow5::menu1_Edit_Changebgcolor_EvMenuActive(CControl* control) {
    colordialog1.SetColor(lxColor(lxString::FromUTF8(SpareParts.GetBGColor())));
    colordialog1.Run();
}

void CPWindow5::colordialog1_EvOnClose(int retId) {
    if (retId) {
        SpareParts.SetBGColor((const char*)colordialog1.GetColor().GetAsString(lxC2S_HTML_SYNTAX).utf8_str());
        update_all = 1;
    }
}

void CPWindow5::_EvOnHide(CControl* control) {
    timer1.SetRunState(0);
    board* pboard = PICSimLab.GetBoard();
    if (pboard) {
        pboard->SetUseSpareParts(0);
    }
    if (Window4.GetVisible()) {
        Oscilloscope.UpdatePinList();
    }
    for (unsigned int i = 0; i < SpareParts.GetCount(); i++) {
        SpareParts.GetPart(i)->Stop();
    }
}

void CPWindow5::pmenu2_Move_EvMenuActive(CControl* control) {
    PartToMove = PartSelected;
    lxSetCursor(lxCursor(lxCURSOR_SIZENWSE));
}

void CPWindow5::pmenu2_Rotate_EvMenuActive(CControl* control) {
    int orientation = SpareParts.GetPart(PartSelected)->GetOrientation();

    orientation++;
    if (orientation > 3)
        orientation = 0;

    SpareParts.GetPart(PartSelected)->SetOrientation(orientation);

    update_all = 1;
}

void CPWindow5::pmenu2_Delete_EvMenuActive(CControl* control) {
    PartToMove = -1;
    SpareParts.DeletePart(PartSelected);
    update_all = 1;
}

std::string CPWindow5::GetPartHelpURL(const int partid) {
    int pid = (partid < 0) ? PartSelected : partid;
    part* Part = SpareParts.GetPart(pid);
    if (Part == NULL) {
        return "";
    }

    char stemp[256];
    snprintf(stemp, 256, "https://lcgamboa.github.io/picsimlab_docs/%s/%s", _VERSION_,
             (const char*)Part->GetHelpURL().c_str());
    return std::string(stemp);
}

std::string CPWindow5::GetExamplesHelpURL(const int partid) {
    int pid = (partid < 0) ? PartSelected : partid;
    part* Part = SpareParts.GetPart(pid);
    if (Part == NULL) {
        return "";
    }

    std::string pname = Part->GetName();
    for (char& c : pname) {
        if (c == ' ') {
            c = '_';
        }
    }

    char stemp[256];
    snprintf(stemp, sizeof(stemp), "https://lcgamboa.github.io/picsimlab_examples/parts_%s.html", pname.c_str());
    return std::string(stemp);
}

void CPWindow5::pmenu2_Help_EvMenuActive(CControl* control) {
    std::string url = GetPartHelpURL();
    if (!url.empty()) {
        lxLaunchDefaultBrowser(lxString::FromUTF8(url));
    }
}

void CPWindow5::pmenu2_About_EvMenuActive(CControl* control) {
    Message_sz(lxString::FromUTF8("Part " + SpareParts.GetPart(PartSelected)->GetName() + "\nDeveloped by " +
                                  SpareParts.GetPart(PartSelected)->GetAboutInfo()),
               400, 200);
}

void CPWindow5::menu1_Help_Contents_EvMenuActive(CControl* control) {
#ifdef EXT_BROWSER
    // lxLaunchDefaultBrowser("file://"+share + "docs/picsimlab.html");
    char stemp[256];
    snprintf(stemp, 256, "https://lcgamboa.github.io/picsimlab_docs/%s/SpareParts.html", _VERSION_);
    lxLaunchDefaultBrowser(lxString::FromUTF8(stemp));
#else
    Window2.html1.SetLoadFile(PICSimLab.GetSharePath() + "docs/picsimlab.html");
    Window2.Show();
#endif
}

void CPWindow5::menu1_Help_About_EvMenuActive(CControl* control) {
    char stemp[256];
    snprintf(stemp, 256, "Developed by L.C. Gamboa\n <lcgamboa@yahoo.com>\n Version: %s %s %s %s", _VERSION_, _DATE_,
             _ARCH_, _PKG_);
    Message_sz(lxString::FromUTF8(stemp), 400, 200);
}

void CPWindow5::filedialog1_EvOnClose(int retId) {
    if (retId && (SpareParts.Getfdtype() == -1)) {
        if ((filedialog1.GetType() == (lxFD_SAVE | lxFD_CHANGE_DIR))) {
            if (PICSimLab.SystemCmd(PSC_FILEEXISTS, filedialog1.GetFileName().utf8_str())) {
                if (!Dialog_sz(
                        lxString::FromUTF8("Overwriting file: ") + basename(filedialog1.GetFileName()) + lxT("?"), 400,
                        200))
                    return;
            }
            SpareParts.SaveConfig((const char*)filedialog1.GetFileName().utf8_str());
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
                filedialog1.GetFileName().c_str());
#endif
        }

        if ((filedialog1.GetType() == (lxFD_OPEN | lxFD_CHANGE_DIR))) {
            SpareParts.LoadConfig((const char*)filedialog1.GetFileName().utf8_str());
        }
    } else if (retId && (SpareParts.Getfdtype() == -2)) {
        if ((filedialog1.GetType() == (lxFD_SAVE | lxFD_CHANGE_DIR))) {
            if (PICSimLab.SystemCmd(PSC_FILEEXISTS, filedialog1.GetFileName().utf8_str())) {
                if (!Dialog_sz(lxT("Overwriting file: ") + basename(filedialog1.GetFileName()) + lxT("?"), 400, 200))
                    return;
            }
            SpareParts.SavePinAlias((const char*)filedialog1.GetFileName().utf8_str());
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
                filedialog1.GetFileName().c_str());
#endif
        }

        if ((filedialog1.GetType() == (lxFD_OPEN | lxFD_CHANGE_DIR))) {
            SpareParts.LoadPinAlias((const char*)filedialog1.GetFileName().utf8_str(), 1);
        }
    } else if (SpareParts.Getfdtype() >= 0) {
        SpareParts.GetPart(SpareParts.Getfdtype())->filedialog_EvOnClose(retId);
        SpareParts.Setfdtype(-1);
    }
}

int CPWindow5::OnCanvasCmd(const CanvasCmd_t cmd) {
    if ((cmd.partn < 0) || (cmd.partn >= MAX_PARTS)) {
        return -1;
    }

    switch (cmd.cmd) {
        case CC_INIT:
            Window5.Canvas[cmd.partn].Init(cmd.Init.sx, cmd.Init.sy, cmd.Init.angle);
            return 0;
            break;
        case CC_CHANGESCALE:
            Window5.Canvas[cmd.partn].ChangeScale(cmd.ChangeScale.sx, cmd.ChangeScale.sy);
            return 0;
            break;
        case CC_END:
            Window5.Canvas[cmd.partn].End();
            return 0;
            break;
        case CC_SETBITMAP:
            if ((cmd.SetBitmap.BitmapId < 0) || (cmd.SetBitmap.BitmapId >= (MAX_PARTS * 2)) ||
                (Window5.Bitmaps[cmd.SetBitmap.BitmapId] == NULL)) {
                return -1;
            }
            Window5.Canvas[cmd.partn].SetBitmap(Window5.Bitmaps[cmd.SetBitmap.BitmapId], cmd.SetBitmap.xs,
                                                cmd.SetBitmap.ys);
            return 0;
            break;
        case CC_SETCOLOR:
            Window5.Canvas[cmd.partn].SetColor(cmd.SetColor.r, cmd.SetColor.g, cmd.SetColor.b);
            return 0;
            break;
        case CC_SETFGCOLOR:
            Window5.Canvas[cmd.partn].SetFgColor(cmd.SetFgColor.r, cmd.SetFgColor.g, cmd.SetFgColor.b);
            return 0;
            break;
        case CC_SETBGCOLOR:
            Window5.Canvas[cmd.partn].SetBgColor(cmd.SetBgColor.r, cmd.SetBgColor.g, cmd.SetBgColor.b);
            return 0;
            break;
        case CC_SETFONTSIZE:
            Window5.Canvas[cmd.partn].SetFontSize(cmd.SetFontSize.pointsize);
            return 0;
            break;
        case CC_SETFONTWEIGHT:
            Window5.Canvas[cmd.partn].SetFontWeight(cmd.SetFontWeight.weight);
            return 0;
            break;
        case CC_SETLINEWIDTH:
            Window5.Canvas[cmd.partn].SetLineWidth(cmd.SetLineWidth.lwidth);
            return 0;
            break;
        case CC_POINT:
            Window5.Canvas[cmd.partn].Point(cmd.Point.x, cmd.Point.y);
            return 0;
            break;
        case CC_LINE:
            Window5.Canvas[cmd.partn].Line(cmd.Line.x1, cmd.Line.y1, cmd.Line.x2, cmd.Line.y2);
            return 0;
            break;
        case CC_RECTANGLE:
            Window5.Canvas[cmd.partn].Rectangle(cmd.Rectangle.filled, cmd.Rectangle.x, cmd.Rectangle.y,
                                                cmd.Rectangle.width, cmd.Rectangle.height);
            return 0;
            break;
        case CC_CIRCLE:
            Window5.Canvas[cmd.partn].Circle(cmd.Circle.filled, cmd.Circle.x, cmd.Circle.y, cmd.Circle.radius);
            return 0;
            break;
        case CC_ROTATEDTEXT:
            Window5.Canvas[cmd.partn].RotatedText(lxString::FromUTF8(cmd.RotatedText.str), cmd.RotatedText.x,
                                                  cmd.RotatedText.y, cmd.RotatedText.angle);
            return 0;
            break;
        case CC_TEXTONRECT: {
            lxRect rect;
            rect.x = cmd.TextOnRect.rect.x;
            rect.y = cmd.TextOnRect.rect.y;
            rect.width = cmd.TextOnRect.rect.width;
            rect.height = cmd.TextOnRect.rect.height;
            Window5.Canvas[cmd.partn].TextOnRect(lxString::FromUTF8(cmd.TextOnRect.str), rect, cmd.TextOnRect.align);
            return 0;
        } break;
        case CC_POLYGON:
            Window5.Canvas[cmd.partn].Polygon(cmd.Polygon.filled, (lxPoint*)cmd.Polygon.points, cmd.Polygon.npoints);
            return 0;
            break;
        case CC_PUTBITMAP:
            if ((cmd.PutBitmap.BitmapId < 0) || (cmd.PutBitmap.BitmapId >= (MAX_PARTS * 2)) ||
                (Window5.Bitmaps[cmd.PutBitmap.BitmapId] == NULL)) {
                return -1;
            }
            Window5.Canvas[cmd.partn].PutBitmap(Window5.Bitmaps[cmd.PutBitmap.BitmapId], cmd.PutBitmap.x,
                                                cmd.PutBitmap.y);
            return 0;
            break;
        case CC_GETBGCOLOR: {
            lxColor bgc = Window5.Canvas[cmd.partn].GetBgColor();
            *cmd.GetBgColor.r = bgc.Red();
            *cmd.GetBgColor.g = bgc.Green();
            *cmd.GetBgColor.b = bgc.Blue();
            return 0;
        } break;
        case CC_CREATE:
            if ((cmd.Create.BitmapId < 0) || (cmd.Create.BitmapId >= (MAX_PARTS * 2)) ||
                (Window5.Bitmaps[cmd.Create.BitmapId] == NULL)) {
                return -1;
            }
            Window5.Canvas[cmd.partn].Create(Window5.GetWWidget(), Window5.Bitmaps[cmd.Create.BitmapId]);
            return 0;
            break;
        case CC_DESTROY:
            Window5.Canvas[cmd.partn].Destroy();
            break;
        case CC_DELETE:
            Window5.Canvas[cmd.partn].Destroy();
            for (unsigned int i = cmd.partn; (i < SpareParts.GetCount()) && (i + 1 < MAX_PARTS); i++) {
                Window5.Canvas[i] = Window5.Canvas[i + 1];
            }
            break;
        case CC_FREEBITMAP:
            if ((cmd.FreeBitmap.BitmapId < 0) || (cmd.FreeBitmap.BitmapId >= (MAX_PARTS * 2))) {
                return -1;
            }
            if (Window5.Bitmaps[cmd.FreeBitmap.BitmapId]) {
                delete Window5.Bitmaps[cmd.FreeBitmap.BitmapId];
                Window5.Bitmaps[cmd.FreeBitmap.BitmapId] = NULL;
                return 0;
            }
            break;
        case CC_GETBITMAPSIZE: {
            if ((cmd.GetBitmapSize.BitmapId < 0) || (cmd.GetBitmapSize.BitmapId >= (MAX_PARTS * 2)) ||
                (Window5.Bitmaps[cmd.GetBitmapSize.BitmapId] == NULL)) {
                return -1;
            }
            lxSize ps = Window5.Bitmaps[cmd.GetBitmapSize.BitmapId]->GetSize();
            *cmd.GetBitmapSize.w = ps.GetWidth();
            *cmd.GetBitmapSize.h = ps.GetHeight();
            return 0;
        } break;
        case CC_LOADIMAGE: {
            lxImage image(&Window5);
            if (image.LoadFile(lxString::FromUTF8(GetLocalFile(cmd.LoadImage.fname)), cmd.LoadImage.orientation,
                               cmd.LoadImage.scale, cmd.LoadImage.scale, cmd.LoadImage.usealpha)) {
                // find enpty bitmap
                int bid = -1;
                for (int i = 0; i < (MAX_PARTS * 2); i++) {
                    if (Window5.Bitmaps[i] == NULL) {
                        bid = i;
                        break;
                    }
                }
                if ((bid >= 0) && (bid < (MAX_PARTS * 2))) {
                    Window5.Bitmaps[bid] = new lxBitmap(&image, &Window5);
                    image.Destroy();
                    return bid;
                }
            }
            printf("PICSimLab: Erro CC_LOADIMAGE!\n");
            return -1;
        } break;
        case CC_CREATEIMAGE: {
            lxImage image(&Window5);
            if (image.CreateBlank(cmd.CreateImage.width, cmd.CreateImage.height, cmd.CreateImage.orientation,
                                  cmd.CreateImage.scale, cmd.CreateImage.scale)) {
                // find empty bitmap
                int bid = -1;
                for (int i = 0; i < (MAX_PARTS * 2); i++) {
                    if (Window5.Bitmaps[i] == NULL) {
                        bid = i;
                        break;
                    }
                }
                if ((bid >= 0) && (bid < (MAX_PARTS * 2))) {
                    Window5.Bitmaps[bid] = new lxBitmap(&image, &Window5);
                    image.Destroy();
                    return bid;
                }
            }
            printf("PICSimLab: Erro CC_CREATEIMAGE!\n");
            return -1;
        } break;
        case CC_ARC:
            Window5.Canvas[cmd.partn].Arc(cmd.Arc.filled, cmd.Arc.x1, cmd.Arc.y1, cmd.Arc.x2, cmd.Arc.y2, cmd.Arc.xc,
                                          cmd.Arc.yc);
            break;
        case CC_ELLIPTICARC:
            Window5.Canvas[cmd.partn].EllipticArc(cmd.EllipticArc.filled, cmd.EllipticArc.x, cmd.EllipticArc.y,
                                                  cmd.EllipticArc.width, cmd.EllipticArc.height, cmd.EllipticArc.start,
                                                  cmd.EllipticArc.end);
            break;
        case CC_LINES:
            Window5.Canvas[cmd.partn].Lines((lxPoint*)cmd.Lines.points, cmd.Lines.npoints);
            break;
        case CC_LAST:
        default:
            break;
    }
    return -1;
}

int CPWindow5::OnWindowCmd(const int id, const char* ControlName, const PICSimLabWindowAction action, const char* Value,
                           void* ReturnBuff) {
    CControl* ctrl = NULL;
    int wid = -1;

    if (id >= 0) {
        if (ControlName) {
            ctrl = Window5.Windows[id]->GetChildByName(lxString::FromUTF8(ControlName));
        } else {
            ctrl = Window5.Windows[id];
        }

        if (ctrl == NULL) {
            return -1;
        }
    } else if (action == PWA_WINDOWCREATE) {  // find empty window
        for (int i = 0; i < MAX_PARTS; i++) {
            if (Window5.Windows[i] == NULL) {
                wid = i;
                break;
            }
        }

        if (wid == -1) {
            return -1;
        }
    } else {
        return -1;
    }

    switch (action) {
        case PWA_COMBOPROPEV:
            if (!strcmp(Value, "1")) {
                ((CCombo*)ctrl)->EvOnComboChange = EVONCOMBOCHANGE & CPWindow5::PropComboChange;
            } else {
                ((CCombo*)ctrl)->EvOnComboChange = NULL;
            }
            break;
        case PWA_COMBOPARTEV:
            if (!strcmp(Value, "1")) {
                ((CCombo*)ctrl)->EvOnComboChange = EVONCOMBOCHANGE & CPWindow5::PartEvent;
            } else {
                ((CCombo*)ctrl)->EvOnComboChange = NULL;
            }
            break;

        case PWA_SPINPROPEV:
            if (!strcmp(Value, "1")) {
                ((CSpin*)ctrl)->EvOnChangeSpin = EVONCHANGESPIN & CPWindow5::PropSpinChange;
            } else {
                ((CSpin*)ctrl)->EvOnChangeSpin = NULL;
            }
            break;

        case PWA_EDITPARTEV:
            if (!strcmp(Value, "1")) {
                ((CEdit*)ctrl)->EvKeyboardPress = EVKEYBOARDPRESS & CPWindow5::PartKeyEvent;
            } else {
                ((CEdit*)ctrl)->EvKeyboardPress = NULL;
            }
            break;

        case PWA_WINDOWCREATE: {
            Window5.Windows[wid] = new CPWindow();
            ctrl = Window5.Windows[wid];
            ctrl->SetName(lxString::FromUTF8(ControlName));  // must be the same as in xml
            ctrl->SetVisible(0);
            ((CPWindow*)ctrl)->SetCanDestroy(false);
            Application->ACreateWindow(((CPWindow*)ctrl));
            return wid;
        } break;
        case PWA_WINDOWPARTEV:
            if (!strcmp(Value, "1")) {
                ((CPWindow*)ctrl)->EvOnShow = EVONCOMBOCHANGE & CPWindow5::PartEvent;
            } else {
                ((CPWindow*)ctrl)->EvOnShow = NULL;
            }
            break;

        case PWA_BUTTONPARTEV:
            if (!strcmp(Value, "1")) {
                ((CButton*)ctrl)->EvMouseButtonRelease = EVMOUSEBUTTONRELEASE & CPWindow5::PartButtonEvent;
            } else {
                ((CButton*)ctrl)->EvMouseButtonRelease = NULL;
            }
            break;

        default:
            return Window1.WinCmd(ctrl, action, Value, ReturnBuff);
            break;
    }

    return 0;
}