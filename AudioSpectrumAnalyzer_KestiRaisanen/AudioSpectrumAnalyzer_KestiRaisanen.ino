#include <Adafruit_NeoMatrix.h>
#include <gamma.h>
#include <arduinoFFT.h>
#include <math.h> 

#define SAMPLES 64   
#define PIN 7
#define BRIGHTNESS 50
#define HOLD_TIME 1000 

arduinoFFT FFT = arduinoFFT();

Adafruit_NeoMatrix matrix = Adafruit_NeoMatrix(32, 8, PIN,
  NEO_MATRIX_TOP     + NEO_MATRIX_RIGHT +
  NEO_MATRIX_COLUMNS + NEO_MATRIX_PROGRESSIVE,
  NEO_GRB            + NEO_KHZ800);

double reaali[SAMPLES];
double imaginaari[SAMPLES];
const byte binMap[32] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,
                         16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31};
int ledHeights[32];


int peak[32];
int peakDelay[32];


bool lastButtonState = HIGH;
unsigned long buttonPressTime = 0;
bool peakHoldMode = false;


int mode = 0;
uint16_t barColor;
uint16_t backgroundColor;
uint16_t peakColor = matrix.Color(255,40,0);

void setup() {
  pinMode(8, INPUT_PULLUP);
  matrix.begin();
  matrix.setTextWrap(false);
  matrix.setBrightness(BRIGHTNESS);

  for(int i=0;i<32;i++){
    ledHeights[i] = 0;
    peak[i] = 0;
    peakDelay[i] = 0;
  }

  ADMUX = (1 << REFS0) | (1 << MUX2) | (1 << MUX0);
  ADCSRA = (1 << ADEN) | (1 << ADSC) | (1 << ADATE) | (1 << ADPS2) | (1 << ADPS0);
}

void loop() {
  bool current = digitalRead(8);


  if(lastButtonState == HIGH && current == LOW){
    buttonPressTime = millis(); 
  }
  if(lastButtonState == LOW && current == HIGH){
    unsigned long held = millis() - buttonPressTime;
    if(held < HOLD_TIME){
      // lyhyt painallus
      mode++;
      if(mode > 2) mode = 0;
    } else {
      // pitkä painallus
      peakHoldMode = !peakHoldMode;
    }
  }
  lastButtonState = current;


  switch(mode){
    case 0:
      barColor = matrix.Color(255,120,0);
      backgroundColor = 10;
      break;
    case 1:
      barColor = matrix.Color(50,255,50);
      backgroundColor = 63500;
      break;
    case 2:
      barColor = matrix.Color(0,255,255);
      backgroundColor = 5;
      break;
  }

  // Näytteiden keruu
  for(int i=0;i<SAMPLES;i++){
    while(!(ADCSRA & (1<<ADIF)));
    ADCSRA |= (1<<ADIF);
    int value = ADC - 512;
    reaali[i] = value;
    imaginaari[i] = 0;
  }

  // FFT
  FFT.Windowing(reaali, SAMPLES, FFT_WIN_TYP_HAMMING, FFT_FORWARD);
  FFT.Compute(reaali, imaginaari, SAMPLES, FFT_FORWARD);
  FFT.ComplexToMagnitude(reaali, imaginaari, SAMPLES);

  matrix.fillScreen(backgroundColor);

  for(int i=0;i<32;i++){
    double val = reaali[binMap[i]];
    int newHeight = (int)(4*log10(val)-3.0);
    newHeight = constrain(newHeight,0,8);

    // pehmennys
    if(newHeight < ledHeights[i]) ledHeights[i]--;
    else ledHeights[i] = newHeight;

    if(peakHoldMode){
      if(ledHeights[i] > peak[i]){
        peak[i] = ledHeights[i];
        peakDelay[i] = 3; // kuinka kauan huippu pysyy
      } else {
        if(peakDelay[i] > 0) peakDelay[i]--;
        else if(peak[i] > 0) peak[i]--;
      }
    } else {
      peak[i] = 0;
      peakDelay[i] = 0;
    }

    // piirrä palkki
    for(int y=0;y<ledHeights[i];y++){
      matrix.drawPixel(i,7-y,barColor);
    }

    // piirrä peak
    if(peakHoldMode && peak[i]>0){
      matrix.drawPixel(i,7-peak[i],peakColor);
    }
  }

  matrix.show();
}