
/*
  PowerUI.h - Library for mesure Irms and x with voltage
*/
#ifndef PowerUI_h
#define  PowerUI_h

#include "Arduino.h"

#define ANALOGIN 34               // Pin for analog input
#define AVRATIO 30                // Current-to-voltage ratio (30 A / 1 V for SCT-013-030)
#define VOLTAGE 230               // rms voltage given by provider

class PowerUI
{
  private:
    double offsetI = 1650.0; // Initial DC offset estimate (~1.65 V = 1650 mV)
  public:
    double calcVI (unsigned int timeout);
   
};

#endif
