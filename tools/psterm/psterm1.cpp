#include "psterm1.h"
#include "psterm1_d.cpp"

CPWindow1 Window1;

/* line ending*/
enum
{
  LE_NONE,
  LE_NL,
  LE_CR,
  LE_NL_CR,
};

/* Receive buffer: at 115200 baud ~1152 bytes arrive per 100ms tick. */
#define RX_BUFF_SIZE 4096
#define TX_BUFF_MAX (64 * 1024)
#define TERM_MAX_LINES 1000
#define TERM_MAX_LINE_LEN 1024

static lxString SerialBytesToLxString(const unsigned char *data, unsigned int len)
{
  std::string out;
  out.reserve(len);

  unsigned int i = 0;
  while (i < len)
  {
    unsigned char c = data[i];
    if (c == 0)
    {
      /* NUL would truncate a C string; ignore it. */
      i++;
      continue;
    }
    if (c < 0x80)
    {
      out.push_back((char)c);
      i++;
      continue;
    }

    int extra = 0;
    unsigned int cp = 0;
    if ((c & 0xE0) == 0xC0)
    {
      extra = 1;
      cp = c & 0x1F;
    }
    else if ((c & 0xF0) == 0xE0)
    {
      extra = 2;
      cp = c & 0x0F;
    }
    else if ((c & 0xF8) == 0xF0)
    {
      extra = 3;
      cp = c & 0x07;
    }
    else
    {
      out.push_back('?');
      i++;
      continue;
    }

    if (i + (unsigned int)extra >= len)
    {
      out.push_back('?');
      i++;
      continue;
    }

    bool valid = true;
    for (int k = 1; k <= extra; k++)
    {
      unsigned char cc = data[i + k];
      if ((cc & 0xC0) != 0x80)
      {
        valid = false;
        break;
      }
      cp = (cp << 6) | (cc & 0x3F);
    }

    if (!valid ||
        (extra == 1 && cp < 0x80) ||
        (extra == 2 && cp < 0x800) ||
        (extra == 3 && (cp < 0x10000 || cp > 0x10FFFF)) ||
        (cp >= 0xD800 && cp <= 0xDFFF))
    {
      out.push_back('?');
      i++;
      continue;
    }

    out.append((const char *)&data[i], extra + 1);
    i += extra + 1;
  }

  return lxString::FromUTF8(out.c_str(), out.size());
}

FILE *fopen_UTF8(const char *fname, const char *mode)
{
#ifndef _WIN_
  return fopen(fname, mode);
#else
  int newSize;

  std::string filePath(fname);
  std::wstring filePathW;
  filePathW.resize(filePath.size());
  newSize = MultiByteToWideChar(CP_UTF8, 0, filePath.c_str(), filePath.length(),
                                const_cast<wchar_t *>(filePathW.c_str()), filePath.length());
  filePathW.resize(newSize);

  std::string fileMode(mode);
  std::wstring fileModeW;
  fileModeW.resize(fileMode.size());
  newSize = MultiByteToWideChar(CP_UTF8, 0, fileMode.c_str(), fileMode.length(),
                                const_cast<wchar_t *>(fileModeW.c_str()), fileMode.length());
  fileModeW.resize(newSize);

  return _wfopen(filePathW.c_str(), fileModeW.c_str());
#endif
}

// Implementation

void CPWindow1::_EvOnCreate(CControl *control)
{

  connected = 0;
  serialfd = INVALID_SERIAL;
  lending = LE_NL_CR;
  txbuf.clear();
  txpos = 0;

  text1.SetFontFamily(lxFONTFAMILY_TELETYPE);

  char *resp = serial_port_list();

  if (resp)
  {
    combo3.SetItems(resp);
    combo3.SetText(combo3.GetItem(0));
    free(resp);
  }
  else
  {
    combo3.SetItems("");
    combo3.SetText(lxT(""));
    printf("No serial ports found!\n");
  }

  combo1.SetText("Both NL and CR");
  combo2.SetText("9600");

  home = lxGetUserDataDir(lxT("psterm")).utf8_str();

  if (lxFileExists(lxString::FromUTF8(home)))
  {
    FILE *fpref = fopen_UTF8(home.c_str(), "r");
    if (fpref)
    {
      char line[1024];
      if (fgets(line, sizeof(line), fpref))
      {
        int baudrate = 0;
        int lineending = 0;
        char port[512];
        if (sscanf(line, "%d; %d; %511[^\r\n]", &baudrate, &lineending, port) == 3)
        {
          size_t len = strlen(port);
          while ((len > 0) && ((port[len - 1] == ' ') || (port[len - 1] == '\t')))
          {
            port[--len] = 0;
          }

          if ((baudrate > 0) && (lineending >= LE_NONE) && (lineending <= LE_NL_CR) &&
              (port[0] != 0))
          {
            lending = lineending;
            combo3.SetText(lxString::FromUTF8(port));
            combo2.SetText(itoa(baudrate));

            switch (lending)
            {
            case LE_NONE:
              combo1.SetText("No line ending");
              break;
            case LE_NL:
              combo1.SetText("New line");
              break;
            case LE_CR:
              combo1.SetText("Carriage return");
              break;
            case LE_NL_CR:
              combo1.SetText("Both NL and CR");
              break;
            default:
              break;
            }
          }
          else
          {
            printf("Invalid preferences file\n");
          }
        }
        else
        {
          printf("Error reading preferences file\n");
        }
      }

      fclose(fpref);
    }
  }
}

void CPWindow1::edit1_EvKeyboardPress(CControl *control, const unsigned int key, const unsigned int hkey, const unsigned int mask)
{
  if (key == 13)
  {
    button1_EvMouseButtonClick(control, 0, 0, 0, 0);
  }
}

void CPWindow1::ClosePort(void)
{
  timer1.SetRunState(0);
  serial_port_close(&serialfd);
  connected = 0;
  txbuf.clear();
  txpos = 0;
  combo3.SetEnable(1);
  togglebutton1.SetCheck(0);
  togglebutton1.SetText(lxT("Open"));
  edit1.SetEnable(0);
  button1.SetEnable(0);
}

void CPWindow1::SendPending(void)
{
  while (connected && (txpos < txbuf.size()))
  {
    long ret = serial_port_send_buff(serialfd,
                                     (const unsigned char *)txbuf.data() + txpos,
                                     (unsigned int)(txbuf.size() - txpos));
    if (ret > 0)
    {
      txpos += (size_t)ret;
    }
    else if (ret == 0)
    {
      /* EAGAIN/EWOULDBLOCK: retry on next timer tick. */
      break;
    }
    else
    {
      lxString msg = lxT("Error sending data");
      const char *err = serial_port_error();
      if (err && err[0])
      {
        msg += lxT(": ") + lxString::FromUTF8(err);
      }
      ClosePort();
      text1.AddLine(msg);
      return;
    }
  }

  if (txpos >= txbuf.size())
  {
    txbuf.clear();
    txpos = 0;
  }
}

void CPWindow1::button1_EvMouseButtonClick(CControl *control, const unsigned int button, const unsigned int x, const unsigned int y, const unsigned int state)
{
  if (!connected)
  {
    return;
  }

  lxString text = edit1.GetText();
  std::string data((const char *)text.utf8_str());

  switch (lending)
  {
  case LE_NL:
    data += '\n';
    break;
  case LE_CR:
    data += '\r';
    break;
  case LE_NL_CR:
    data += "\r\n";
    break;
  default:
    break;
  }

  if (((txbuf.size() - txpos) + data.size()) > TX_BUFF_MAX)
  {
    Message(lxT("Send buffer full, please wait"));
    return;
  }

  txbuf.append(data);
  edit1.SetText(lxT(""));
  SendPending();
}

void CPWindow1::button2_EvMouseButtonClick(CControl *control, const unsigned int button, const unsigned int x, const unsigned int y, const unsigned int state)
{
  text1.Clear();
}

void CPWindow1::_EvOnShow(CControl *control)
{ 
  int w, h;
  w = GetWidth();
  h = GetHeight();

  edit1.SetWidth(w - 100);
  text1.SetWidth(w - 29);

  button1.SetX(w - 85);
  button2.SetX(w - 90);
  combo1.SetX(w - 405);
  combo2.SetX(w - 215);

  text1.SetHeight(h - 260);

  button2.SetY(h - 124);
  combo1.SetY(h - 123);
  combo2.SetY(h - 123);
}

void CPWindow1::togglebutton1_EvOnToggleButton(CControl *control)
{

  if (!togglebutton1.GetCheck())
  {
    ClosePort();
  }
  else
  {
    lxString port = combo3.GetText();
    if (serial_port_open(&serialfd, (const char *)port.utf8_str()))
    {
      if (serial_port_cfg(serialfd, (float)std::atoi((const char *)combo2.GetText().utf8_str())) > 0)
      {
        connected = 1;
        txbuf.clear();
        txpos = 0;
        combo3.SetEnable(0);
        togglebutton1.SetText(lxT("Close"));
        edit1.SetEnable(1);
        button1.SetEnable(1);
        text1.Clear();
        timer1.SetRunState(1);
      }
      else
      {
        lxString msg = lxT("Error configuring serial port: ") + port;
        const char *err = serial_port_error();
        if (err && err[0])
        {
          msg += lxT(" (") + lxString::FromUTF8(err) + lxT(")");
        }
        ClosePort();
        Message(msg);
        text1.AddLine(msg);
      }
    }
    else
    {
      lxString msg = lxT(" Error open serial port: ") + port;
      const char *err = serial_port_error();
      if (err && err[0])
      {
        msg += lxT(" (") + lxString::FromUTF8(err) + lxT(")");
      }
      ClosePort();
      Message(msg);
      text1.AddLine(msg);
    }
  }
}

void CPWindow1::combo1_EvOnComboChange(CControl *control)
{
  char buff[32];
  snprintf(buff, sizeof(buff), "%s", (const char *)combo1.GetText().utf8_str());

  if (!strcmp(buff, "No line ending"))
  {
    lending = LE_NONE;
  }
  else if (!strcmp(buff, "New line"))
  {
    lending = LE_NL;
  }
  else if (!strcmp(buff, "Carriage return"))
  {
    lending = LE_CR;
  }
  else if (!strcmp(buff, "Both NL and CR"))
  {
    lending = LE_NL_CR;
  }
}

void CPWindow1::combo2_EvOnComboChange(CControl *control)
{
  if (connected)
  {
    if (serial_port_cfg(serialfd, (float)std::atoi((const char *)combo2.GetText().utf8_str())) <= 0)
    {
      lxString msg = lxT("Error configuring serial port");
      const char *err = serial_port_error();
      if (err && err[0])
      {
        msg += lxT(": ") + lxString::FromUTF8(err);
      }
      ClosePort();
      Message(msg);
      text1.AddLine(msg);
    }
  }
}

void CPWindow1::timer1_EvOnTime(CControl *control)
{
  if (!connected)
  {
    return;
  }

  SendPending();
  if (!connected)
  {
    return;
  }

  unsigned char buff[RX_BUFF_SIZE];
  unsigned int ptr = 0;
  bool fatal = false;

  while (ptr < RX_BUFF_SIZE)
  {
    long ret = serial_port_rec_buff(serialfd, &buff[ptr], RX_BUFF_SIZE - ptr);
    if (ret > 0)
    {
      ptr += (unsigned int)ret;
    }
    else if (ret < 0)
    {
      fatal = true;
      break;
    }
    else
    {
      break;
    }
  }

  if (ptr)
  {
    lxString str = SerialBytesToLxString(buff, ptr);
    if (str.length() > 0)
    {
      text1.Append(str);
      if ((text1.GetCountLines() > 0) &&
          (text1.GetLine(text1.GetCountLines() - 1).length() > TERM_MAX_LINE_LEN))
      {
        text1.Append(lxT("\n"));
      }
      while (text1.GetCountLines() > TERM_MAX_LINES)
      {
        text1.SetCursorPos(0);
        text1.DelLine();
      }
    }
  }

  if (fatal)
  {
    lxString msg = lxT("Serial port disconnected");
    const char *err = serial_port_error();
    if (err && err[0])
    {
      msg += lxT(": ") + lxString::FromUTF8(err);
    }
    ClosePort();
    text1.AddLine(msg);
  }
}

void CPWindow1::_EvOnDestroy(CControl *control)
{
  timer1.SetRunState(0);
  connected = 0;
  txbuf.clear();
  txpos = 0;
  serial_port_close(&serialfd);

  FILE *fpref = fopen_UTF8(home.c_str(), "w");
  if (fpref)
  {
    int baudrate = std::atoi((const char *)combo2.GetText().utf8_str());
    std::string port((const char *)combo3.GetText().utf8_str());
    fprintf(fpref, "%d; %d; %.511s\n", baudrate, lending, port.c_str());
    fclose(fpref);
  }
  else
  {
    printf("Error writing preferences file\n");
  }
}

void CPWindow1::menu1_File_Exit_EvMenuActive(CControl *control)
{
  WDestroy();
}

void CPWindow1::menu1_Help_Contents_EvMenuActive(CControl *control)
{
  lxString stemp;
  stemp.Printf(lxT("https://lcgamboa.github.io/picsimlab_docs/%s/PICSimLabSerialTerm.html"), lxT(_VERSION_));
  lxLaunchDefaultBrowser(stemp);
}

void CPWindow1::menu1_Help_About_EvMenuActive(CControl *control)
{
  Message(lxT("Developed by L.C. Gamboa\n <lcgamboa@yahoo.com>\n Version: ") + lxString(lxT(_VERSION_)));
}
