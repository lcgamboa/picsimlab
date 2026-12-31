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

#include "util.h"
#include <string.h>

#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#ifdef _WIN_
#include <windows.h>
#endif

std::string FloatStrFormat(const char* str, const float value) {
    char stemp[256];
    snprintf(stemp, 256, str, value);
    return std::string(stemp);
}

static int FGetLine(FILE* file, std::string& str) {
    char line[5000];

    if (file) {
        if (fgets(line, sizeof(line), file) == NULL) {
            str.clear();
            return false;
        }

        size_t len = strlen(line);
        if ((len > 0) && (line[len - 1] == '\n')) {
            line[--len] = '\0';
            if ((len > 0) && (line[len - 1] == '\r')) {
                line[--len] = '\0';
            }
        }

        str = line;
        return true;
    } else {
        printf("fatal error in function fgetline!\n");
        exit(-1);
    }
}

int LoadFromFile(std::vector<std::string>& strlist, const char* fname) {
    FILE* fin;
    std::string line;
    fin = fopen_UTF8(fname, "r");

    if (fin) {
        strlist.clear();
        while (FGetLine(fin, line)) {
            strlist.push_back(line);
        }
        fclose(fin);
        return 1;
    }
    return 0;
}

int SaveToFile(std::vector<std::string> strlist, const char* fname) {
    FILE* fout;
    fout = fopen_UTF8(fname, "w");

    if (fout) {
        for (unsigned int i = 0; i < strlist.size(); i++) {
            fprintf(fout, "%s\n", strlist[i].c_str());
        }
        fclose(fout);
        return 1;
    }
    return 0;
}

int SplitPrefsLine(const std::string& line, std::string& name, std::string& value) {
    std::vector<char> buffer(line.begin(), line.end());
    buffer.push_back('\0');

    char* saveptr = NULL;
    char* pname = strtok_r(buffer.data(), "\t= ", &saveptr);
    strtok_r(NULL, " ", &saveptr);
    char* pvalue = strtok_r(NULL, "\"", &saveptr);

    if ((pname == NULL) || (pvalue == NULL)) {
        return 0;
    }

    name = pname;
    value = pvalue;
    return 1;
}

int ParseIntPref(const std::string& text, int& value) {
    if (text.empty()) {
        return 0;
    }

    errno = 0;
    char* end = NULL;
    long v = strtol(text.c_str(), &end, 10);

    if ((end == text.c_str()) || (errno == ERANGE) || (v < INT_MIN) || (v > INT_MAX)) {
        return 0;
    }

    while ((*end == ' ') || (*end == '\t') || (*end == '\r') || (*end == '\n')) {
        end++;
    }

    if (*end != '\0') {
        return 0;
    }

    value = (int)v;
    return 1;
}

int ParseDoublePref(const std::string& text, double& value) {
    if (text.empty()) {
        return 0;
    }

    errno = 0;
    char* end = NULL;
    double v = strtod(text.c_str(), &end);

    if ((end == text.c_str()) || (errno == ERANGE) || (!std::isfinite(v))) {
        return 0;
    }

    while ((*end == ' ') || (*end == '\t') || (*end == '\r') || (*end == '\n')) {
        end++;
    }

    if (*end != '\0') {
        return 0;
    }

    value = v;
    return 1;
}

int CopyPrefString(char* dest, size_t size, const std::string& value) {
    if ((dest == NULL) || (size == 0)) {
        return 0;
    }

    int n = snprintf(dest, size, "%s", value.c_str());
    return ((n >= 0) && ((size_t)n < size));
}

FILE* fopen_UTF8(const char* fname, const char* mode) {
#ifndef _WIN_
    return fopen(fname, mode);
#else
    int newSize;

    std::string filePath(fname);
    std::wstring filePathW;
    filePathW.resize(filePath.size());
    newSize = MultiByteToWideChar(CP_UTF8, 0, filePath.c_str(), filePath.length(),
                                  const_cast<wchar_t*>(filePathW.c_str()), filePath.length());
    filePathW.resize(newSize);

    std::string fileMode(mode);
    std::wstring fileModeW;
    fileModeW.resize(fileMode.size());
    newSize = MultiByteToWideChar(CP_UTF8, 0, fileMode.c_str(), fileMode.length(),
                                  const_cast<wchar_t*>(fileModeW.c_str()), fileMode.length());
    fileModeW.resize(newSize);

    return _wfopen(filePathW.c_str(), fileModeW.c_str());
#endif
}

FILE* freopen_UTF8(const char* fname, const char* mode, FILE* stream) {
#ifndef _WIN_
    return freopen(fname, mode, stream);
#else
    int newSize;

    std::string filePath(fname);
    std::wstring filePathW;
    filePathW.resize(filePath.size());
    newSize = MultiByteToWideChar(CP_UTF8, 0, filePath.c_str(), filePath.length(),
                                  const_cast<wchar_t*>(filePathW.c_str()), filePath.length());
    filePathW.resize(newSize);

    std::string fileMode(mode);
    std::wstring fileModeW;
    fileModeW.resize(fileMode.size());
    newSize = MultiByteToWideChar(CP_UTF8, 0, fileMode.c_str(), fileMode.length(),
                                  const_cast<wchar_t*>(fileModeW.c_str()), fileMode.length());
    fileModeW.resize(newSize);

    return _wfreopen(filePathW.c_str(), fileModeW.c_str(), stream);
#endif
}

std::string GetLocalFile(const std::string file) {
    /*
    #ifndef __WXMSW__
        if (file.Contains("http")) {
            lxString appname = lowercase(basename(Application->Aargv[0]));

            lxString name = file.substr(file.find(".com/") + 4, file.length());

            lxString local;

            local.Printf("%s/%s_local/%s", (const char*)TempDir.c_str(), (const char*)appname.c_str(),
                         (const char*)name.c_str());

            if (lxSystemCmd(PSC_FILEEXISTS,local)) {
                return local;
            }

            SystemCmd(PSC_CREATEDIR,dirname(local));

            lxString cmd = "cd \"" + dirname(local) + "\"; wget --inet4-only \"" + file + "\"";

            system((const char*)cmd.c_str());

            return local;
        }
    #endif
    */
    // local file
    return file;
}
