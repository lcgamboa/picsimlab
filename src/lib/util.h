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

#ifndef UTIL
#define UTIL

#include <string>
#include <vector>

std::string FloatStrFormat(const char* str, const float value);
int LoadFromFile(std::vector<std::string>& strlist, const char* fname);
int SaveToFile(std::vector<std::string> strlist, const char* fname);
int SplitPrefsLine(const std::string& line, std::string& name, std::string& value);
int ParseIntPref(const std::string& text, int& value);
int ParseDoublePref(const std::string& text, double& value);
int CopyPrefString(char* dest, size_t size, const std::string& value);
FILE* fopen_UTF8(const char* fname, const char* mode);
FILE* freopen_UTF8(const char* fname, const char* mode, FILE* stream);
std::string GetLocalFile(const std::string file);

#endif  // UTIL