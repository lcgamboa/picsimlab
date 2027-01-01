/* ########################################################################

   PICSimLab - Programmable IC Simulator Laboratory

   ########################################################################

   Copyright (c) : 2010-2027 Luis Claudio Gambôa Lopes <lcgamboa@yahoo.com>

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

#ifndef BOARD_McLab1_H
#define BOARD_McLab1_H

#include "../devices/swbounce.h"
#include "../sim_backend/bsim_picsim.h"

#define BOARD_McLab1_Name "McLab1"

class cboard_McLab1 : public bsim_picsim {
private:
    unsigned char p_BT[4];
    unsigned char jmp[1];
    unsigned int lm1[18];  // luminosidade media display
    unsigned int lm2[18];  // luminosidade media display

    void RegisterRemoteControl(void) override;
    SWBounce_t bounce;

public:
    // Return the board name
    std::string GetName(void) override { return BOARD_McLab1_Name; };
    std::string GetAboutInfo(void) override { return "L.C. Gamboa \n <lcgamboa@yahoo.com>"; };
    cboard_McLab1(void);
    ~cboard_McLab1(void);
    void Draw(void) override;
    void Run_CPU(void) override;
    std::string GetSupportedDevices(void) override { return "PIC16F628A,PIC16F648A,PIC16F84A,"; };
    // Return a list of supported IDEs in project wizard
    std::string GetSupportedIDEs(void) override { return "MPLAB X IDE,"; };
    void Reset(void) override;
    void EvMouseButtonPress(unsigned int button, unsigned int x, unsigned int y, unsigned int state) override;
    void EvMouseButtonRelease(unsigned int button, unsigned int x, unsigned int y, unsigned int state) override;
    void EvKeyPress(unsigned int key, unsigned int mask) override;
    void EvKeyRelease(unsigned int key, unsigned int mask) override;
    void RefreshStatus(void) override;
    void WritePreferences(void) override;
    void ReadPreferences(char* name, char* value) override;
    unsigned short GetInputId(char* name) override;
    unsigned short GetOutputId(char* name) override;
    int GetDefaultClock(void) override { return 4; };
};

#endif /* BOARD_McLab1_H */
