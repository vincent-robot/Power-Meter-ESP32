#include "Arduino.h"
#include "PowerUI.h"
#include <WebSerial.h>

double PowerUI::calcVI(unsigned int timeout)
{
  unsigned int numberOfSamples = 0;                        //This is now incremented
  int sampleI;
  double filteredI;                                //Low-pass filter output
  double sqI = 0.0, sumI = 0.0;                    //sq = squared, sum = Sum


//-------------------------------------------------------------------------------------------------------------------------
// 1) Main measurement loop
//-------------------------------------------------------------------------------------------------------------------------
long start = millis();    //millis()-start makes sure it doesnt get stuck in the loop if there is an error.
while ((millis()-start)<timeout)
  {
    numberOfSamples++;                       //Count number of times looped.

    //-----------------------------------------------------------------------------
    // A) Read in raw voltage and current samples
    //-----------------------------------------------------------------------------
    sampleI = analogRead(ANALOGIN);                 //Read in raw current signal

    //-----------------------------------------------------------------------------
    // B) Apply digital low pass filters to extract the 2.5 V or 1.65 V dc offset,
    //     then subtract this - signal is now centred on 0 counts.
    //-----------------------------------------------------------------------------
    offsetI = offsetI + ((sampleI - offsetI) / 1024.0);
    filteredI = sampleI - offsetI;
      
     //-----------------------------------------------------------------------------
    // C) Root-mean-square method current
    //-----------------------------------------------------------------------------
    sqI = filteredI * filteredI;                //1) square current values
    sumI += sqI;                                //2) sum
  }


//-------------------------------------------------------------------------------------------------------------------------
// 3) Post loop calculations
//-------------------------------------------------------------------------------------------------------------------------
  //Calculation of the root of the mean of the voltage and current squared (rms)
  //Calibration coefficients applied.
  if (numberOfSamples == 0) {
    return 0.0;
  }
  double I_RATIO = ((ADCVOLTAGE * AVRATIO ) / SAMPLINGSCALE);
  double Irms = I_RATIO * sqrt(sumI / numberOfSamples);

  //Calculation power values
  double apparentPower = VOLTAGE * Irms;

  return apparentPower;
}
