#ifndef CPWINDOW1
#define CPWINDOW1

#include <lxrad.h>
#include <string>
#include "serial_port.h"

class CPWindow1 : public CPWindow
{
public:
  // lxrad automatic generated block start, don't edit below!
  /*#Controls*/
  CEdit edit1;
  CButton button1;
  CCombo combo1;
  CCombo combo2;
  CText text1;
  CButton button2;
  CToggleButton togglebutton1;
  CCombo combo3;
  CTimer timer1;
  CMenu menu1;
  CStatusbar statusbar1;
  CPMenu menu1_File;
  CPMenu menu1_Help;
  CItemMenu menu1_File_Exit;
  CItemMenu menu1_Help_Contents;
  CItemMenu menu1_Help_About;
  /*#Events*/
  void _EvOnCreate(CControl *control);
  void _EvOnDestroy(CControl *control);
  void _EvOnShow(CControl *control);
  void edit1_EvKeyboardPress(CControl *control, const unsigned int key, const unsigned int hkey, const unsigned int mask);
  void button1_EvMouseButtonClick(CControl *control, const unsigned int button, const unsigned int x, const unsigned int y, const unsigned int state);
  void combo1_EvOnComboChange(CControl *control);
  void combo2_EvOnComboChange(CControl *control);
  void button2_EvMouseButtonClick(CControl *control, const unsigned int button, const unsigned int x, const unsigned int y, const unsigned int state);
  void togglebutton1_EvOnToggleButton(CControl *control);
  void timer1_EvOnTime(CControl *control);
  void menu1_File_Exit_EvMenuActive(CControl *control);
  void menu1_Help_Contents_EvMenuActive(CControl *control);
  void menu1_Help_About_EvMenuActive(CControl *control);

  /*#Others*/
  CPWindow1(void);
  // lxrad automatic generated block end, don't edit above!

  int connected;
  serialfd_t serialfd;
  int lending;

  std::string home;
  std::string txbuf;
  size_t txpos;

  void ClosePort(void);
  void SendPending(void);
};

extern CPWindow1 Window1;

#endif /*#CPWINDOW1*/
