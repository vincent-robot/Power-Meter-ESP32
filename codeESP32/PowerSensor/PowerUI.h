
/*
  PowerUI.h - Library for mesure Irms and x with voltage
*/
#ifndef PowerUI_h
#define  PowerUI_h

#include "Arduino.h"

#define ANALOGIN 34               // Pin for analog input
#define SAMPLINGSCALE 4095        // number of volue for 12 bits sampling
#define AVRATIO 30
#define ADCVOLTAGE 3.3
#define VOLTAGE 230                   // rms voltage given by provider

class PowerUI
{
  private:
    double offsetI = 2048.0; // Initial DC offset estimate (~1.65 V on 12-bit ADC)
  public:
    double calcVI (unsigned int timeout);
   
};

#endif
