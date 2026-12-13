/* ########################################################################

   PICSimLab - Programmable IC Simulator Laboratory

   ########################################################################

   Copyright (c) : 2010-2026 Luis Claudio Gambôa Lopes <lcgamboa@yahoo.com>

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

#ifndef BOARD_PIC_H
#define BOARD_PIC_H

#include "../lib/board.h"
#include "../lib/serial_port.h"

#include "../devices/mplabxd.h"

class bsim_picsim : virtual public board {
public:
    bsim_picsim(void);
    int DebugInit(int dtyppe) override;
    std::string GetDebugName(void) override { return "MDB"; };
    void DebugLoop(void) override;
    int CpuInitialized(void) override;
    void MSetSerial(const char* port) override;
    int MInit(const char* processor, const char* fname, float freq) override;
    void MEnd(void) override;
    int MGetArchitecture(void) override;
    std::string GetSimBackends(void) override { return "PICSim,"; };
    std::string GetDebuggers(void) override { return "MDB,"; };
    int MDumpMemory(const char* fname) override;
    void MEraseFlash(void) override;
    void MSetFreq(float freq) override;
    float MGetFreq(void) override;
    void MSetVCC(float vcc) override;
    float MGetVCC(void) override;
    float MGetInstClockFreq(void) override;
    unsigned int MGetPinCount(void) override;
    std::string MGetPinName(unsigned int pin) override;
    void MSetPin(unsigned int pin, unsigned char value) override;
    void MSetPinDOV(unsigned int pin, unsigned char ovalue) override;
    void MSetPinOAV(unsigned int pin, float value) override;
    void MSetAPin(unsigned int pin, float value) override;
    unsigned char MGetPin(unsigned int pin) override;
    const picpin* MGetPinsValues(void) override;
    float* MGetPinOAVPtr(unsigned int pin) override;
    void MStep(void) override;
    void MStepResume(void) override;
    int MReset(int flags) override;
    int MGetResetPin(void) override;
    int MGetIOUpdated(void) override;
    void MClearIOUpdated(void) override;
    unsigned short* DBGGetProcID_p(void) override;
    unsigned int DBGGetPC(void) override;
    void DBGSetPC(unsigned int pc) override;
    unsigned char* DBGGetRAM_p(void) override;
    unsigned char* DBGGetROM_p(void) override;
    unsigned char* DBGGetCONFIG_p(void) override;
    unsigned char* DBGGetID_p(void) override;
    unsigned char* DBGGetEEPROM_p(void) override;
    unsigned int DBGGetRAMSize(void) override;
    unsigned int DBGGetROMSize(void) override;
    unsigned int DBGGetCONFIGSize(void) override;
    unsigned int DBGGetIDSize(void) override;
    unsigned int DBGGetEEPROM_Size(void) override;
    unsigned int DBGGetRAMLAWR(void) override;
    unsigned int DBGGetRAMLARD(void) override;
    int GetDefaultClock(void) override { return 8; };
    int GetUARTRX(const int uart_num) override;
    int GetUARTTX(const int uart_num) override;
    std::string GetUARTStrStatus(const int uart_num) override;
    void RefreshStatus(void) override;

protected:
    _pic pic;
    int family;
    unsigned char error_flags;
};

#endif /* BOARD_PIC_H */
