/* ########################################################################

   PICSimLab - Programmable IC Simulator Laboratory

   ########################################################################

   Copyright (c) : 2020-2026  Luis Claudio Gambôa Lopes <lcgamboa@yahoo.com>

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

#include "other_ETH_w5500.h"
#include "../lib/oscilloscope.h"
#include "../lib/picsimlab.h"
#include "../lib/spareparts.h"

/* outputs */
enum { O_P3, O_P5, O_P6, O_P7, O_P8, O_P9, O_LPWR, O_LLINK, O_LACT, O_STAT };

/* inputs */
enum { I_CONN, I_STAT };

/*
const char pin_names[10][10] = {
 "3.3V",
 "5V",
 "MISO",
 "GND",
 "MOSI",
 "RST",
 "SCS",
 "INT",
 "SCLK",
 "NC"
};

const char pin_values[10][10] = {
 "+3.3V",
 "+5V",
 {4},
 "GND",
 {0},
 {1},
 {2},
 {5},
 {3},
 "NC"
};
 */

static PCWProp pcwprop[11] = {{PCW_LABEL, "P1-V3.3       +3.3V"},
                              {PCW_LABEL, "P2-V5.0       +5V"},
                              {PCW_COMBO, "P3-MISO"},
                              {PCW_LABEL, "P4-GND ,GND"},
                              {PCW_COMBO, "P5-MOSI"},
                              {PCW_COMBO, "P6-RST"},
                              {PCW_COMBO, "P7-SCS"},
                              {PCW_COMBO, "P8-INT"},
                              {PCW_COMBO, "P9-SCLK"},
                              {PCW_LABEL, "P10-NC"},
                              {PCW_END, ""}};

cpart_ETH_w5500::cpart_ETH_w5500(const unsigned x, const unsigned y, const char* name, const char* type, board* pboard_,
                                 const int id_)
    : part(x, y, name, type, pboard_, id_) {
    eth_w5500_init(&ethw);

    pins[0] = 0;
    pins[1] = 0;
    pins[2] = 0;
    pins[3] = 0;
    pins[4] = 0;
    pins[5] = 0;

    _ret = -1;

    link = 1;
    SetPCWProperties(pcwprop);

    PinCount = 6;
    Pins = pins;

    pins_connected = 0;

    memset(&sts, 0, 8 * 4 * sizeof(unsigned int));
}

cpart_ETH_w5500::~cpart_ETH_w5500(void) {
    SpareParts.CanvasCmd({.partn = id, .cmd = CC_FREEBITMAP, .FreeBitmap{BitmapId}});
    SpareParts.CanvasCmd({.partn = id, .cmd = CC_DESTROY});
    eth_w5500_end(&ethw);
}

void cpart_ETH_w5500::Reset(void) {
    eth_w5500_rst(&ethw);
}

void cpart_ETH_w5500::DrawOutput(const unsigned int i) {
    unsigned int c;
    int n;
    char status[10];
    char sport[10];

    switch (output[i].id) {
        case O_LPWR:
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{255, 0, 0}});
            SpareParts.CanvasCmd(
                {.partn = id,
                 .cmd = CC_RECTANGLE,
                 .Rectangle{1, output[i].x1, output[i].y1, output[i].x2 - output[i].x1, output[i].y2 - output[i].y1}});
            break;
        case O_LACT:
            c = 255 * ((eth_w5500_get_leds(&ethw) & 0x08) > 0);
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{c, c, 0}});
            SpareParts.CanvasCmd(
                {.partn = id,
                 .cmd = CC_RECTANGLE,
                 .Rectangle{1, output[i].x1, output[i].y1, output[i].x2 - output[i].x1, output[i].y2 - output[i].y1}});
            break;
        case O_LLINK:
            SpareParts.CanvasCmd({.partn = id,
                                  .cmd = CC_SETCOLOR,
                                  .SetColor{0, (unsigned int)(255 * (eth_w5500_get_leds(&ethw) & 0x01)), 0}});
            SpareParts.CanvasCmd(
                {.partn = id,
                 .cmd = CC_RECTANGLE,
                 .Rectangle{1, output[i].x1, output[i].y1, output[i].x2 - output[i].x1, output[i].y2 - output[i].y1}});
            break;
        case O_STAT:
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{9, 21, 59}});
            SpareParts.CanvasCmd(
                {.partn = id,
                 .cmd = CC_RECTANGLE,
                 .Rectangle{1, output[i].x1, output[i].y1, output[i].x2 - output[i].x1, output[i].y2 - output[i].y1}});

            for (n = 0; n < 8; n++) {
                SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{155, 155, 155}});
                memset(status, 0, 10);
                status[0] = '1' + n;
                switch (ethw.Socket[n][Sn_MR] & 0x0F) {
                    case Sn_MR_CLOSE:
                        status[1] = 'C';
                        break;
                    case Sn_MR_TCP:
                        status[1] = 'T';
                        break;
                    case Sn_MR_UDP:
                        status[1] = 'U';
                        break;
                    case S0_MR_MACRAW:
                        status[1] = 'M';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                }

                switch (ethw.Socket[n][Sn_SR]) {
                    case SOCK_CLOSED:
                        status[2] = 'C';
                        break;
                    case SOCK_INIT:
                        status[2] = 'I';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 255, 255}});
                        break;
                    case SOCK_LISTEN:
                        status[2] = 'L';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 255, 255}});
                        break;
                    case SOCK_SYNSENT:
                        status[2] = 'S';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 255, 255}});
                        break;
                    case SOCK_ESTABLISHED:
                        status[2] = 'E';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 255, 255}});
                        break;
                    case SOCK_CLOSE_WAIT:
                        status[2] = 'W';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 255, 255}});
                        break;
                    case SOCK_UDP:
                        status[2] = 'U';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{0, 255, 0}});
                        break;
                    case SOCK_MACRAW:
                        status[2] = 'M';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                }

                switch (ethw.status[n]) {
                    case ER_BIND:
                        status[3] = 'B';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                    case ER_SEND:
                        status[3] = 'S';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                    case ER_RECV:
                        status[3] = 'R';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                    case ER_LIST:
                        status[3] = 'L';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                    case ER_REUSE:
                        status[3] = 'U';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                    case ER_CONN:
                        status[3] = 'C';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                    case ER_SHUT:
                        status[3] = 'D';
                        SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{255, 0, 0}});
                        break;
                    default:
                        status[3] = ' ';
                        break;
                }

                snprintf(sport, sizeof(sport), "%i", ethw.bindp[n]);
                if (n < 4) {
                    SpareParts.CanvasCmd({.partn = id,
                                          .cmd = CC_ROTATEDTEXT,
                                          .RotatedText{status, output[i].x1 + (n * 30), output[i].y1, 0}});
                    SpareParts.CanvasCmd({.partn = id,
                                          .cmd = CC_ROTATEDTEXT,
                                          .RotatedText{sport, output[i].x1 + (n * 35), output[i].y1 + 30, 0}});
                } else {
                    SpareParts.CanvasCmd({.partn = id,
                                          .cmd = CC_ROTATEDTEXT,
                                          .RotatedText{status, output[i].x1 + ((n - 4) * 30), output[i].y1 + 15, 0}});
                    SpareParts.CanvasCmd({.partn = id,
                                          .cmd = CC_ROTATEDTEXT,
                                          .RotatedText{sport, output[i].x1 + ((n - 4) * 35), output[i].y1 + 45, 0}});
                }
            }
            break;
        default:
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFONTSIZE, .SetFontSize{8}});
            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETCOLOR, .SetColor{49, 61, 99}});
            SpareParts.CanvasCmd(
                {.partn = id,
                 .cmd = CC_RECTANGLE,
                 .Rectangle{1, output[i].x1, output[i].y1, output[i].x2 - output[i].x1, output[i].y2 - output[i].y1}});

            SpareParts.CanvasCmd({.partn = id, .cmd = CC_SETFGCOLOR, .SetFgColor{155, 155, 155}});

            int pinv = output[i].id - O_P3;
            int pin = 0;
            switch (pinv) {
                case 0:
                case 4:
                    pin = (!pinv ? 4 : 5);
                    if (pins[pin] == 0)
                        SpareParts.CanvasCmd(
                            {.partn = id, .cmd = CC_ROTATEDTEXT, .RotatedText{"NC", output[i].x1, output[i].y2, 90.0}});
                    else
                        SpareParts.CanvasCmd(
                            {.partn = id,
                             .cmd = CC_ROTATEDTEXT,
                             .RotatedText{SpareParts.GetPinName(pins[pin]).c_str(), output[i].x1, output[i].y2, 90.0}});
                    break;
                case 1:
                case 2:
                case 3:
                    pinv++;
                case 5:
                    pin = pinv - 2;
                    if (pins[pin] == 0)
                        SpareParts.CanvasCmd(
                            {.partn = id, .cmd = CC_ROTATEDTEXT, .RotatedText{"NC", output[i].x1, output[i].y2, 90.0}});
                    else
                        SpareParts.CanvasCmd(
                            {.partn = id,
                             .cmd = CC_ROTATEDTEXT,
                             .RotatedText{SpareParts.GetPinName(pins[pin]).c_str(), output[i].x1, output[i].y2, 90.0}});
            }
            break;
    }
}

unsigned short cpart_ETH_w5500::GetInputId(char* name) {
    if (strcmp(name, "CN_CONN") == 0)
        return I_CONN;
    if (strcmp(name, "ST_STAT") == 0)
        return I_STAT;

    printf("Error input '%s' don't have a valid id! \n", name);
    return INVALID_ID;
}

unsigned short cpart_ETH_w5500::GetOutputId(char* name) {
    if (strcmp(name, "PN_3") == 0)
        return O_P3;
    if (strcmp(name, "PN_5") == 0)
        return O_P5;
    if (strcmp(name, "PN_6") == 0)
        return O_P6;
    if (strcmp(name, "PN_7") == 0)
        return O_P7;
    if (strcmp(name, "PN_8") == 0)
        return O_P8;
    if (strcmp(name, "PN_9") == 0)
        return O_P9;
    if (strcmp(name, "LD_PWR") == 0)
        return O_LPWR;
    if (strcmp(name, "LD_LINK") == 0)
        return O_LLINK;
    if (strcmp(name, "LD_ACT") == 0)
        return O_LACT;
    if (strcmp(name, "ST_STAT") == 0)
        return O_STAT;

    printf("Error output '%s' don't have a valid id! \n", name);
    return INVALID_ID;
}

std::string cpart_ETH_w5500::GetPreferencesStr(void) {
    return "input_pin:MOSI, input_pin:RST, input_pin:SCS, input_pin:SCLK, output_pin:MISO, output_pin:INT";
}

std::string cpart_ETH_w5500::WritePreferences(void) {
    char prefs[256];

    snprintf(prefs, sizeof(prefs), "%hhu,%hhu,%hhu,%hhu,%hhu,%hhu", pins[0], pins[1], pins[2], pins[3], pins[4], pins[5]);

    return prefs;
}

int cpart_ETH_w5500::ReadPreferences(std::string value) {
    int ret = sscanf(value.c_str(), "%hhu,%hhu,%hhu,%hhu,%hhu,%hhu", &pins[0], &pins[1], &pins[2], &pins[3], &pins[4],
                     &pins[5]);

    Reset();
    return ret;
}

void cpart_ETH_w5500::RegisterRemoteControl(void) {
    output_ids[O_STAT]->status = (void*)&ethw;
}

void cpart_ETH_w5500::ConfigurePropertiesWindow(void) {
    SetPCWComboWithPinNames("combo3", pins[4]);
    SetPCWComboWithPinNames("combo5", pins[0]);
    SetPCWComboWithPinNames("combo6", pins[1]);
    SetPCWComboWithPinNames("combo7", pins[2]);
    SetPCWComboWithPinNames("combo8", pins[5]);
    SetPCWComboWithPinNames("combo9", pins[3]);
}

void cpart_ETH_w5500::ReadPropertiesWindow(void) {
    pins[4] = GetPWCComboSelectedPin("combo3");
    pins[0] = GetPWCComboSelectedPin("combo5");
    pins[1] = GetPWCComboSelectedPin("combo6");
    pins[2] = GetPWCComboSelectedPin("combo7");
    pins[5] = GetPWCComboSelectedPin("combo8");
    pins[3] = GetPWCComboSelectedPin("combo9");
}

void cpart_ETH_w5500::PreProcess(void) {
    eth_w5500_process(&ethw);

    pins_connected = (pins[0] != 0) && (pins[2] != 0) && (pins[3] != 0);
}

void cpart_ETH_w5500::Process(void) {
    if (pins_connected) {
        const picpin* ppins = SpareParts.GetPinsValues();

        unsigned short ret = 0;

        ret = eth_w5500_io(&ethw, ppins[pins[0] - 1].value, ppins[pins[3] - 1].value, ppins[pins[2] - 1].value,
                           ppins[pins[1] - 1].value);

        if (!ppins[pins[2] - 1].value)  // if CS is active, update output
        {
            if (_ret != ret) {
                SpareParts.SetPin(pins[4], (ret & 0x01) > 0);
                SpareParts.SetPin(pins[5], (ret & 0x02) > 0);
            }
            _ret = ret;
        } else {
            _ret = 0xFF;  // invalid value
        }
    } else {
        _ret = 0xFF;  // invalid value
    }
}

void cpart_ETH_w5500::OnMouseButtonPress(unsigned int inputId, unsigned int button, unsigned int x, unsigned int y,
                                         unsigned int state) {
    switch (inputId) {
        case I_CONN:
            link ^= 1;
            eth_w5500_set_link(&ethw, link);
            break;
    }
}

void cpart_ETH_w5500::PostProcess(void) {
    if (output_ids[O_LACT]->value != (eth_w5500_get_leds(&ethw) & 0x08)) {
        output_ids[O_LACT]->value = eth_w5500_get_leds(&ethw) & 0x08;
        output_ids[O_LACT]->update = 1;
    }

    if (output_ids[O_LLINK]->value != (eth_w5500_get_leds(&ethw) & 0x01)) {
        output_ids[O_LLINK]->value = eth_w5500_get_leds(&ethw) & 0x01;
        output_ids[O_LLINK]->update = 1;
    }

    for (int n = 0; n < 8; n++) {
        if ((sts[n][0] != (ethw.Socket[n][Sn_MR] & 0x0F)) || (sts[n][1] != ethw.Socket[n][Sn_SR]) ||
            (sts[n][2] != ethw.status[n]) || (sts[n][3] != ethw.bindp[n])) {
            sts[n][0] = ethw.Socket[n][Sn_MR] & 0x0F;
            sts[n][1] = ethw.Socket[n][Sn_SR];
            sts[n][2] = ethw.status[n];
            sts[n][3] = ethw.bindp[n];
            output_ids[O_STAT]->update = 1;
            break;
        }
    }
}

part_init(PART_ETH_W5500_Name, cpart_ETH_w5500, "Other");
