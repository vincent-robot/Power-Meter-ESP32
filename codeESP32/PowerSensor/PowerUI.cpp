#include "Arduino.h"
#include "PowerUI.h"

double PowerUI::calcVI(unsigned int timeout)
{
  unsigned int numberOfSamples = 0;                // Count of samples taken
  uint32_t sampleI;                                // Calibrated ADC reading in mV
  double filteredI;                                // Low-pass filter output in mV
  double sqI = 0.0, sumI = 0.0;                    // sq = squared, sum = sum


//-------------------------------------------------------------------------------------------------------------------------
// 1) Main measurement loop
//-------------------------------------------------------------------------------------------------------------------------
unsigned long start = millis(); // unsigned long handles millis() wrap-around cleanly
while ((millis() - start) < timeout)
  {
    numberOfSamples++;                       //Count number of times looped.

    //-----------------------------------------------------------------------------
    // A) Read calibrated current sensor voltage in mV
    //-----------------------------------------------------------------------------
    sampleI = analogReadMilliVolts(ANALOGIN);       // eFuse-calibrated reading (mV)

    //-----------------------------------------------------------------------------
    // B) Apply digital low pass filter to extract the ~1650 mV DC offset,
    //    then subtract this - signal is now centred on 0 mV.
    //-----------------------------------------------------------------------------
    offsetI = offsetI + ((sampleI - offsetI) / 1024.0);
    filteredI = sampleI - offsetI;
      
    //-----------------------------------------------------------------------------
    // C) Root-mean-square method current
    //-----------------------------------------------------------------------------
    sqI = filteredI * filteredI;                //1) square voltage values (mV^2)
    sumI += sqI;                                //2) sum
  }


//-------------------------------------------------------------------------------------------------------------------------
// 3) Post loop calculations
//-------------------------------------------------------------------------------------------------------------------------
  if (numberOfSamples == 0) {
    return 0.0;
  }
  double I_RATIO = (AVRATIO / 1000.0); // mV -> V, then multiplied by A/V ratio
  double Irms = I_RATIO * sqrt(sumI / numberOfSamples);

  // Apparent power calculation (VA)
  double apparentPower = VOLTAGE * Irms;

  return apparentPower;
}
