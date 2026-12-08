/*
 * 计算全局均衡器系数，并对音频帧应用均衡与输出增益。
 * Computes global equalizer coefficients and applies equalization and output gain to audio frames.
 */

#include <string.h>
#include "global.h"

static float numPeak[3], denPeak[3], xPeak[2][3], yPeak[2][3];
static float numTilt[3], denTilt[2], xTilt[2][3], yTilt[2][3];

static float knobLowShelfFreq, knobLowShelfFreqOld;
static float knobLowShelfDbGain, knobLowShelfDbGainOld;
static float knobFreq, knobFreqOld;
static float knobQ, knobQOld;
static float knobDbGain, knobDbGainOld;
static float knobHiShelfFreq, knobHiShelfFreqOld;
static float knobHiShelfDbGain, knobHiShelfDbGainOld;
static float knobVolume, knobVolumeOld;

static void peaking(float f0, float Q, float dbGain, float *num, float *den) {
  if (Q < 0.1) Q = 0.1;

  float w0 = 2 * PI * (f0 / FS);
  float a = sinf(w0) / (2 * Q);
  float A = powf(10, dbGain / 40.f);

  num[0] = 1 + a * A;
  num[1] = -2 * cosf(w0);
  num[2] = 1 - a * A;
  den[0] = 1 + (a / A);
  den[1] = num[1];
  den[2] = 1 - (a / A);
}

static void tiltEQ(float bassFc, float bassDbGain, float trebleFc,
                   float trebleDbGain, float *num, float *den) {
  float Boost_T = powf(10, trebleDbGain / 20.f);
  float Boost_B = powf(10, bassDbGain / 20.f);
  float Freq_T = trebleFc;
  float Freq_B = bassFc;

  float A_T = tanf(PI * Freq_T / FS);
  float A_B = tanf(PI * Freq_B / FS);
  float Knum_T = 2 / (1 + (1 / Boost_T));
  float Kden_T = 2 / (1 + Boost_T);
  float Knum_B = 2 / (1 + (1 / Boost_B));
  float Kden_B = 2 / (1 + Boost_B);

  float a10 = A_T + Kden_T;
  float b10 = A_T + Knum_T;
  float a11 = A_T - Kden_T;
  float b11 = A_T - Knum_T;
  float a20 = (A_B * Kden_B) + 1;
  float b20 = (A_B * Knum_B) - 1;
  float a21 = (A_B * Kden_B) - 1;
  float b21 = (A_B * Knum_B) + 1;
  float a0 = a10 * a20;

  num[0] = (b10 * b20) / a0;
  num[1] = ((b10 * b21) + (b11 * b20)) / a0;
  num[2] = (b11 * b21) / a0;
  den[0] = ((a10 * a21) + (a11 * a20)) / a0;
  den[1] = a11 * a21 / a0;
}

void GlobalEQInit(uint16_t *knob, uint16_t *tapTempo) {
  knobLowShelfFreqOld = (float)knob[0];
  knobLowShelfDbGainOld = (float)knob[1] - 12;
  knobFreqOld = (float)knob[2];
  knobQOld = (float)knob[3] * 0.1;
  knobDbGainOld = (float)knob[4] - 12;
  knobHiShelfFreqOld = (float)knob[5];
  knobHiShelfDbGainOld = (float)knob[6] - 12;
  knobVolumeOld = (float)knob[7] * 0.01;

  memset(xPeak, 0, sizeof(xPeak));
  memset(yPeak, 0, sizeof(yPeak));
  memset(xTilt, 0, sizeof(xTilt));
  memset(yTilt, 0, sizeof(yTilt));

  peaking(knobFreqOld, knobQOld, knobDbGainOld, numPeak, denPeak);
  tiltEQ(knobLowShelfFreqOld, knobLowShelfDbGainOld, knobHiShelfFreqOld, knobHiShelfDbGainOld, numTilt, denTilt);
}

void GlobalEQProcess(float *data, uint16_t frameSize, uint16_t *knob, uchar *bypassType, uchar *moduleSwitch, uint16_t *tapTempo, uint16_t *extParam) {
  int i = 0;
  float inputL, inputR;
  float output;

  knobLowShelfFreq = (float)knob[0];
  knobLowShelfDbGain = (float)knob[1] - 12;
  knobFreq = (float)knob[2];
  knobQ = (float)knob[3] * 0.1;
  knobDbGain = (float)knob[4] - 12;
  knobHiShelfFreq = (float)knob[5];
  knobHiShelfDbGain = (float)knob[6] - 12;
  knobVolume = (float)knob[7] * 0.01;

  knobVolumeOld = knobRotateDelta(knobVolumeOld, knobVolume, 0.005);

  for (i = 0; i < frameSize; i += 2) {
    if (*moduleSwitch) {
      inputL = data[i];
      inputR = data[i + 1];

      if (knobFreqOld != knobFreq || knobQOld != knobQ || knobDbGainOld != knobDbGain) {
        knobFreqOld = knobFreq;
        knobQOld = knobQ;
        knobDbGainOld = knobDbGain;
        peaking(knobFreqOld, knobQOld, knobDbGainOld, numPeak, denPeak);
      }

      if (knobLowShelfFreqOld != knobLowShelfFreq || knobLowShelfDbGainOld != knobLowShelfDbGain || knobHiShelfFreqOld != knobHiShelfFreq || knobHiShelfDbGainOld != knobHiShelfDbGain) {
        knobLowShelfFreqOld = knobLowShelfFreq;
        knobLowShelfDbGainOld = knobLowShelfDbGain;
        knobHiShelfFreqOld = knobHiShelfFreq;
        knobHiShelfDbGainOld = knobHiShelfDbGain;
        tiltEQ(knobLowShelfFreqOld, knobLowShelfDbGainOld, knobHiShelfFreqOld, knobHiShelfDbGainOld, numTilt, denTilt);
      }

      xPeak[0][0] = inputL;
      SecondOrderFilterVA(numPeak, denPeak, xPeak[0], yPeak[0]);
      xTilt[0][0] = yPeak[0][0];
      secondOrderFilter(numTilt, denTilt, xTilt[0], yTilt[0]);

      xPeak[1][0] = inputR;
      SecondOrderFilterVA(numPeak, denPeak, xPeak[1], yPeak[1]);
      xTilt[1][0] = yPeak[1][0];
      secondOrderFilter(numTilt, denTilt, xTilt[1], yTilt[1]);

      float outputL = yTilt[0][0] * 2 * knobVolumeOld;
      float outputR = yTilt[1][0] * 2 * knobVolumeOld;

      data[i] = outputL;
      data[i + 1] = outputR;
    } else {
      data[i] = data[i];
      data[i + 1] = data[i + 1];
    }
  }
}
