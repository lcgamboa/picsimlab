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

#include "input_push_buttons.h"
#include "../lib/oscilloscope.h"
#include "../lib/picsimlab.h"
#include "../lib/spareparts.h"

/* outputs */
enum { O_P1, O_P2, O_P3, O_P4, O_P5, O_P6, O_P7, O_P8, O_B1, O_B2, O_B3, O_B4, O_B5, O_B6, O_B7, O_B8, O_J1 };

/* inputs */
enum { I_B1, I_B2, I_B3, I_B4, I_B5, I_B6, I_B7, I_B8, I_J1 };

enum { MODE_NORMAL, MODE_IDEAL };

static PCWProp pcwprop[14] = {{PCW_LABEL, "1 -VCC,+5V"}, {PCW_COMBO, "2 -Out 1"},
                              {PCW_COMBO, "3 -Out 2"},   {PCW_COMBO, "4 -Out 3"},
                              {PCW_COMBO, "5 -Out 4"},   {PCW_COMBO, "6 -Out 5"},
                              {PCW_COMBO, "7 -Out 6"},   {PCW_COMBO, "8 -Out 7"},
                              {PCW_COMBO, "9 -Out 8"},   {PCW_LABEL, "10-GND ,GND"},
                              {PCW_COMBO, "Active"},     {PCW_COMBO, "Mode"},
                              {PCW_SPIN, "Size"},        {PCW_END, ""}};

cpart_pbuttons::cpart_pbuttons(const unsigned x, const unsigned y, const char* name, const char* type, board* pboard_,
                               const int id_)
    : part(x, y, name, type, pboard_, id_) {
    active = 1;
    Size = 0;
    BitmapId = -1;

    ReadMaps();
    OWidth = Width;
    OHeight = Height;

    ChangeSize(8);

    output_pins[0] = 0;
    output_pins[1] = 0;
    output_pins[2] = 0;
    output_pins[3] = 0;
    output_pins[4] = 0;
    output_pins[5] = 0;
    output_pins[6] = 0;
    output_pins[7] = 0;

    output_value[0] = !active;
    output_value[1] = !active;
    output_value[2] = !active;
    output_value[3] = !active;
    output_value[4] = !active;
    output_value[5] = !active;
    output_value[6] = !active;
    output_value[7] = !active;

    mode = MODE_NORMAL;

    SWBounce_init(&bounce, 8);

    SetPCWProperties(pcwprop);

    PinCount = 8;
    Pins = output_pins;
}

void cpart_pbuttons::RegisterRemoteControl(void) {
    input_ids[I_B1]->status = &output_value[0];
    input_ids[I_B1]->update = &output_ids[O_B1]->update;
    input_ids[I_B2]->status = &output_value[1];
    input_ids[I_B2]->update = &output_ids[O_B2]->update;
    input_ids[I_B3]->status = &output_value[2];
    input_ids[I_B3]->update = &output_ids[O_B3]->update;
    input_ids[I_B4]->status = &output_value[3];
    input_ids[I_B4]->update = &output_ids[O_B4]->update;
    input_ids[I_B5]->status = &output_value[4];
    input_ids[I_B5]->update = &output_ids[O_B5]->update;
    input_ids[I_B6]->status = &output_value[5];
    input_ids[I_B6]->update = &output_ids[O_B6]->update;
    input_ids[I_B7]->status = &output_value[6];
    input_ids[I_B7]->update = &output_ids[O_B7]->update;
    input_ids[I_B8]->status = &output_value[7];
    input_ids[I_B8]->update = &output_ids[O_B8]->update;
}

void cpart_pbuttons::Reset(void) {
    // release all
    output_value[0] = !active;
    output_value[1] = !active;
    output_value[2] = !active;
    output_value[3] = !active;
    output_value[4] = !active;
    output_value[5] = !active;
    output_value[6] = !active;
    output_value[7] = !active;

    // force pin update
    SpareParts.SetPin(output_pins[0], !output_value[0]);
    SpareParts.SetPin(output_pins[1], !output_value[1]);
    SpareParts.SetPin(output_pins[2], !output_value[2]);
    SpareParts.SetPin(output_pins[3], !output_value[3]);
    SpareParts.SetPin(output_pins[4], !output_value[4]);
    SpareParts.SetPin(output_pins[5], !output_value[5]);
    SpareParts.SetPin(output_pins[6], !output_value[6]);
    SpareParts.SetPin(output_pins[7], !output_value[7]);

    SpareParts.SetPin(output_pins[0], output_value[0]);
    SpareParts.SetPin(output_pins[1], output_value[1]);
    SpareParts.SetPin(output_pins[2], output_value[2]);
    SpareParts.SetPin(output_pins[3], output_value[3]);
    SpareParts.SetPin(output_pins[4], output_value[4]);
    SpareParts.SetPin(output_pins[5], output_value[5]);
    SpareParts.SetPin(output_pins[6], output_value[6]);
    SpareParts.SetPin(output_pins[7], output_value[7]);
}

cpart_pbuttons::~cpart_pbuttons(void) {
    SpareParts.CanvasCmd({.partn = id, .cmd = CC_FREEBITMAP, .FreeBitmap{BitmapId}});
    SpareParts.CanvasCmd({.partn = id, .cmd = CC_DESTROY});
    SWBounce_end(&bounce);
}

void cpart_pbuttons::DrawOutput(const unsigned int i) {
    switch (output[i].id) {
        case O_P1:
        case O_P2:
        case O_P3:
        case O_P4:
        case O_P5:
        case O_P6:
        case O_P7:
        case O_P8:
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{49, 61, 99}});
            SpareParts.CanvasCmd(
                {.partn = id,
                 .cmd = CC_RECTANGLE,
                 .Rectangle{1, output[i].x1, output[i].y1, output[i].x2 - output[i].x1, output[i].y2 - output[i].y1}});
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 255, 255}});
            if (output_pins[output[i].id - O_P1] == 0)
                SpareParts.CanvasCmd(
                    {.partn = id, .cmd = CC_ROTATEDTEXT, .RotatedText{"NC", output[i].x1, output[i].y1, 0}});
            else
                SpareParts.CanvasCmd({.partn = id,
                                      .cmd = CC_ROTATEDTEXT,
                                      .RotatedText{SpareParts.GetPinName(output_pins[output[i].id - O_P1]).c_str(),
                                                   output[i].x1, output[i].y1, 0}});
            break;
        case O_B1:
        case O_B2:
        case O_B3:
        case O_B4:
        case O_B5:
        case O_B6:
        case O_B7:
        case O_B8:
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{100, 100, 100}});
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_CIRCLE, .Circle{1, output[i].cx, output[i].cy, 10}});
            if (output_value[output[i].id - O_B1] == active) {
                SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{55, 55, 55}});
            } else {
                SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{15, 15, 15}});
            }
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_CIRCLE, .Circle{1, output[i].cx, output[i].cy, 8}});
            break;
    }
}

void cpart_pbuttons::PreProcess(void) {
    if (mode == MODE_NORMAL) {
        const picpin* ppins = SpareParts.GetPinsValues();
        SWBounce_prepare(&bounce, pboard->MGetInstClockFreq());

        for (unsigned int i = 0; i < Size; i++) {
            if (output_pins[i]) {
                if ((ppins[output_pins[i] - 1].dir == PD_IN) && (ppins[output_pins[i] - 1].value != output_value[i])) {
                    SWBounce_bounce(&bounce, i);
                }
            }
        }
        SetAlwaysUpdate(bounce.do_bounce);
    } else {
        for (unsigned int i = 0; i < Size; i++) {
            if (output_pins[i]) {
                SpareParts.SetPin(output_pins[i], output_value[i]);
            }
        }
        SetAlwaysUpdate(0);
    }
}

void cpart_pbuttons::Process(void) {
    if (mode == MODE_NORMAL) {
        const int ret = SWBounce_process(&bounce);
        if (ret) {
            const picpin* ppins = SpareParts.GetPinsValues();

            for (unsigned int i = 0; i < Size; i++) {
                if (bounce.bounce[i]) {
                    if (ret == 1) {
                        SpareParts.SetPin(output_pins[i], !ppins[output_pins[i] - 1].value);
                    } else {
                        SpareParts.SetPin(output_pins[i], output_value[i]);
                    }
                }
            }
        }
    }
}

void cpart_pbuttons::OnMouseButtonPress(unsigned int inputId, unsigned int button, unsigned int x, unsigned int y,
                                        unsigned int state) {
    switch (inputId) {
        case I_B1:
            output_value[0] = active;
            output_ids[O_B1]->update = 1;
            break;
        case I_B2:
            output_value[1] = active;
            output_ids[O_B2]->update = 1;
            break;
        case I_B3:
            output_value[2] = active;
            output_ids[O_B3]->update = 1;
            break;
        case I_B4:
            output_value[3] = active;
            output_ids[O_B4]->update = 1;
            break;
        case I_B5:
            output_value[4] = active;
            output_ids[O_B5]->update = 1;
            break;
        case I_B6:
            output_value[5] = active;
            output_ids[O_B6]->update = 1;
            break;
        case I_B7:
            output_value[6] = active;
            output_ids[O_B7]->update = 1;
            break;
        case I_B8:
            output_value[7] = active;
            output_ids[O_B8]->update = 1;
            break;
    }
}

void cpart_pbuttons::OnMouseButtonRelease(unsigned int inputId, unsigned int button, unsigned int x, unsigned int y,
                                          unsigned int state) {
    switch (inputId) {
        case I_B1:
            output_value[0] = !active;
            output_ids[O_B1]->update = 1;
            break;
        case I_B2:
            output_value[1] = !active;
            output_ids[O_B2]->update = 1;
            break;
        case I_B3:
            output_value[2] = !active;
            output_ids[O_B3]->update = 1;
            break;
        case I_B4:
            output_value[3] = !active;
            output_ids[O_B4]->update = 1;
            break;
        case I_B5:
            output_value[4] = !active;
            output_ids[O_B5]->update = 1;
            break;
        case I_B6:
            output_value[5] = !active;
            output_ids[O_B6]->update = 1;
            break;
        case I_B7:
            output_value[6] = !active;
            output_ids[O_B7]->update = 1;
            break;
        case I_B8:
            output_value[7] = !active;
            output_ids[O_B8]->update = 1;
            break;
    }
}

unsigned short cpart_pbuttons::GetInputId(char* name) {
    if (strcmp(name, "PB_1") == 0)
        return I_B1;
    if (strcmp(name, "PB_2") == 0)
        return I_B2;
    if (strcmp(name, "PB_3") == 0)
        return I_B3;
    if (strcmp(name, "PB_4") == 0)
        return I_B4;
    if (strcmp(name, "PB_5") == 0)
        return I_B5;
    if (strcmp(name, "PB_6") == 0)
        return I_B6;
    if (strcmp(name, "PB_7") == 0)
        return I_B7;
    if (strcmp(name, "PB_8") == 0)
        return I_B8;

    if (strcmp(name, "JP_1") == 0)
        return I_J1;

    printf("Error input '%s' don't have a valid id! \n", name);
    return INVALID_ID;
}

unsigned short cpart_pbuttons::GetOutputId(char* name) {
    if (strcmp(name, "PN_1") == 0)
        return O_P1;
    if (strcmp(name, "PN_2") == 0)
        return O_P2;
    if (strcmp(name, "PN_3") == 0)
        return O_P3;
    if (strcmp(name, "PN_4") == 0)
        return O_P4;
    if (strcmp(name, "PN_5") == 0)
        return O_P5;
    if (strcmp(name, "PN_6") == 0)
        return O_P6;
    if (strcmp(name, "PN_7") == 0)
        return O_P7;
    if (strcmp(name, "PN_8") == 0)
        return O_P8;

    if (strcmp(name, "PB_1") == 0)
        return O_B1;
    if (strcmp(name, "PB_2") == 0)
        return O_B2;
    if (strcmp(name, "PB_3") == 0)
        return O_B3;
    if (strcmp(name, "PB_4") == 0)
        return O_B4;
    if (strcmp(name, "PB_5") == 0)
        return O_B5;
    if (strcmp(name, "PB_6") == 0)
        return O_B6;
    if (strcmp(name, "PB_7") == 0)
        return O_B7;
    if (strcmp(name, "PB_8") == 0)
        return O_B8;

    if (strcmp(name, "JP_1") == 0)
        return O_J1;

    printf("Error output '%s' don't have a valid id! \n", name);
    return INVALID_ID;
}

std::string cpart_pbuttons::GetPreferencesStr(void) {
    return "output_pin:Out 1, output_pin:Out 2, output_pin:Out 3, output_pin:Out 4, output_pin:Out 5, output_pin:Out 6, output_pin:Out 7, output_pin:Out 8, value_active, value_mode, value_size";
}

std::string cpart_pbuttons::WritePreferences(void) {
    char prefs[256];

    snprintf(prefs, sizeof(prefs), "%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%u", output_pins[0], output_pins[1],
            output_pins[2], output_pins[3], output_pins[4], output_pins[5], output_pins[6], output_pins[7], active,
            mode, Size);

    return prefs;
}

int cpart_pbuttons::ReadPreferences(std::string value) {
    unsigned int sz;
    int ret = sscanf(value.c_str(), "%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%hhu,%u", &output_pins[0],
                     &output_pins[1], &output_pins[2], &output_pins[3], &output_pins[4], &output_pins[5],
                     &output_pins[6], &output_pins[7], &active, &mode, &sz);
    output_value[0] = !active;
    output_value[1] = !active;
    output_value[2] = !active;
    output_value[3] = !active;
    output_value[4] = !active;
    output_value[5] = !active;
    output_value[6] = !active;
    output_value[7] = !active;
    ChangeSize(sz);
    return ret;
}

void cpart_pbuttons::ConfigurePropertiesWindow(void) {
    SetPCWComboWithPinNames("combo2", output_pins[0]);
    SetPCWComboWithPinNames("combo3", output_pins[1]);
    SetPCWComboWithPinNames("combo4", output_pins[2]);
    SetPCWComboWithPinNames("combo5", output_pins[3]);
    SetPCWComboWithPinNames("combo6", output_pins[4]);
    SetPCWComboWithPinNames("combo7", output_pins[5]);
    SetPCWComboWithPinNames("combo8", output_pins[6]);
    SetPCWComboWithPinNames("combo9", output_pins[7]);

    SpareParts.WPropCmd("combo11", PWA_COMBOSETITEMS, "HIGH,LOW,");
    if (active)
        SpareParts.WPropCmd("combo11", PWA_COMBOSETTEXT, "HIGH");
    else
        SpareParts.WPropCmd("combo11", PWA_COMBOSETTEXT, "LOW ");

    SpareParts.WPropCmd("combo12", PWA_COMBOSETITEMS, "Ideal,Normal,");
    if (mode)
        SpareParts.WPropCmd("combo12", PWA_COMBOSETTEXT, "Ideal");
    else
        SpareParts.WPropCmd("combo12", PWA_COMBOSETTEXT, "Normal");

    SpareParts.WPropCmd("spin13", PWA_SPINSETMAX, "8");
    SpareParts.WPropCmd("spin13", PWA_SPINSETMIN, "1");
    SpareParts.WPropCmd("spin13", PWA_SPINSETVALUE, std::to_string(Size).c_str());
    SpareParts.WPropCmd("spin13", PWA_SPINPROPEV, "1");

    SpinChange(NULL, Size);
}

void cpart_pbuttons::ReadPropertiesWindow(void) {
    output_pins[0] = GetPWCComboSelectedPin("combo2");
    output_pins[1] = GetPWCComboSelectedPin("combo3");
    output_pins[2] = GetPWCComboSelectedPin("combo4");
    output_pins[3] = GetPWCComboSelectedPin("combo5");
    output_pins[4] = GetPWCComboSelectedPin("combo6");
    output_pins[5] = GetPWCComboSelectedPin("combo7");
    output_pins[6] = GetPWCComboSelectedPin("combo8");
    output_pins[7] = GetPWCComboSelectedPin("combo9");

    char buff[64];
    SpareParts.WPropCmd("combo11", PWA_COMBOGETTEXT, NULL, buff);
    active = (strcmp(buff, "HIGH") == 0);

    SpareParts.WPropCmd("combo12", PWA_COMBOGETTEXT, NULL, buff);

    mode = (strcmp(buff, "Ideal") == 0);

    int size;
    SpareParts.WPropCmd("spin13", PWA_SPINGETVALUE, NULL, &size);
    ChangeSize(size);

    output_value[0] = !active;
    output_value[1] = !active;
    output_value[2] = !active;
    output_value[3] = !active;
    output_value[4] = !active;
    output_value[5] = !active;
    output_value[6] = !active;
    output_value[7] = !active;
}

void cpart_pbuttons::SpinChange(const char* controlname, int value) {
    for (int i = 0; i < 8; i++) {
        char name[20];
        snprintf(name, sizeof(name), "combo%i", i + 2);
        SpareParts.WPropCmd(name, PWA_SETENABLE, std::to_string(i < value).c_str());
    }
}

void cpart_pbuttons::ChangeSize(const unsigned int sz) {
    if (Size != sz) {
        if (BitmapId >= 0) {
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_FREEBITMAP, .FreeBitmap{BitmapId}});
            BitmapId = -1;
        }
        Size = sz;
        if (Size > 8) {
            Size = 8;
        }
        outputc = Size * 2;
        inputc = Size;
        LoadPartImage();
    }
}

void cpart_pbuttons::LoadPartImage(void) {
    if (Size < 8) {
        xoff = (8 - Size) * 62;

        Width = OWidth - xoff;
        Height = OHeight;

        if (BitmapId >= 0) {
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_FREEBITMAP, .FreeBitmap{BitmapId}});
        }
        BitmapId = SpareParts.CanvasCmd(
            {.partn = id, .cmd = CC_CREATEIMAGE, .CreateImage{Width, Height, Scale, 0, Orientation}});

        SpareParts.CanvasCmd({.partn = id, .cmd = CC_DESTROY});
        SpareParts.CanvasCmd({.partn = id, .cmd = CC_CREATE, .Create{BitmapId}});

        int BackBitmap = SpareParts.CanvasCmd(
            {.partn = id,
             .cmd = CC_LOADIMAGE,
             .LoadImage{(PICSimLab.GetSharePath() + "parts/" + Type + "/" + GetPictureFileName()).c_str(), Scale, 0,
                        Orientation}});

        SpareParts.CanvasCmd({.partn = id, .cmd = CC_INIT, .Init{Scale, Scale, Orientation}});
        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{0x31, 0x3d, 0x63}});
        SpareParts.CanvasCmd({.partn = id, .cmd = CC_RECTANGLE, .Rectangle{1, 0, 0, (float)Width, (float)Height}});

        SpareParts.CanvasCmd({.partn = id, .cmd = CC_CHANGESCALE, .ChangeScale{1.0, 1.0}});
        SpareParts.CanvasCmd({.partn = id, .cmd = CC_PUTBITMAP, .PutBitmap{BackBitmap, -xoff * Scale, 0}});

        SpareParts.CanvasCmd({.partn = id, .cmd = CC_CHANGESCALE, .ChangeScale{Scale, Scale}});
        SpareParts.CanvasCmd({.partn = id, .cmd = CC_END});

        SpareParts.CanvasCmd({.partn = id, .cmd = CC_FREEBITMAP, .FreeBitmap{BackBitmap}});

    } else {
        Width = OWidth;
        Height = OHeight;
        xoff = 0;
        part::LoadPartImage();
    }
}

part_init(PART_PUSH_BUTTONS_Name, cpart_pbuttons, "Input");
