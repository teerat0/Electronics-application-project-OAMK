#include <Adafruit_NeoMatrix.h>
#include <arduinoFFT.h>
#include <math.h> 

#define SAMPLES 64   
#define PIN 7
#define BRIGHTNESS 100
#define HOLD_TIME 1000 

arduinoFFT FFT = arduinoFFT();

Adafruit_NeoMatrix matrix = Adafruit_NeoMatrix(32, 8, PIN,
  NEO_MATRIX_TOP     + NEO_MATRIX_RIGHT +
  NEO_MATRIX_COLUMNS + NEO_MATRIX_PROGRESSIVE,
  NEO_GRB            + NEO_KHZ800);

double reaali[SAMPLES];
double imaginaari[SAMPLES];

int8_t ledHeights[32];
int8_t rainPos[32];
uint8_t rainColorIndex[32]; 

// button
bool lastButtonState = HIGH;
unsigned long buttonPressTime = 0;
bool longPressHandled = false;

// modes
int colorMode = 0;       
int displayMode = 0;     

uint16_t barColor;
uint16_t backgroundColor;

// idle
bool idleMode = false;
unsigned long lastAudioTime = 0;
unsigned long idleStartTime = 0;   


const uint8_t cutePalette[6][3] = {
  {255, 80, 80},   // Punainen
  {255, 180, 80},  // Oranssi
  {255, 255, 120}, // Keltainen
  {120, 255, 180}, // Turkoosi
  {120, 180, 255}, // Vaaleansininen
  {200, 120, 255}  // Liila
};

void drawSmile() {
  matrix.fillScreen(0); 
  uint16_t c = matrix.Color(255, 0, 255); // Lämmin keltainen
  
  // Suun aivan alin osa (y = 7). Ei mene ihan reunoihin asti, jotta kurvi mahtuu.
  matrix.fillRect(2, 7, 28, 1, c); 
  /*
    2 → x = aloituskohta vasemmalta
    7 → y = aloituskohta ylhäältä
    28 → leveys (width)
    1 → korkeus (height)
    c → väri
  */
  
  // Suun toinen kerros ylöspäin (y = 6)
  matrix.fillRect(1, 6, 30, 1, c);
  
  // Leveämmät suupielen kurvit nousevat ylöspäin (y = 5)
  matrix.fillRect(0, 5, 2, 1, c);  // Vasen kurvi
  matrix.fillRect(30, 5, 2, 1, c); // Oikea kurvi
  
  // Aivan kurvin terävimmät kärjet vielä pykälän ylemmäs reunoille (y = 4)
  matrix.drawPixel(0, 4, c);
  matrix.drawPixel(31, 4, c);
  
  matrix.show();
}

// MATRIX RAIN
void drawMatrixRain() {
  matrix.fillScreen(0); 

  for(int x = 0; x < 32; x++) {
    if(random(100) < 20) rainPos[x]++;
    
    if(rainPos[x] > 11) { 
      rainPos[x] = 0;
      rainColorIndex[x] = random(6);
    }

    int y = rainPos[x];
    uint8_t cIdx = rainColorIndex[x]; 
    
    uint8_t baseR = cutePalette[cIdx][0];
    uint8_t baseG = cutePalette[cIdx][1];
    uint8_t baseB = cutePalette[cIdx][2];

    for(int i = 0; i < 4; i++){
      int py = y - i;

      uint8_t dim;
      if(i == 0)      dim = 255;
      else if(i == 1) dim = 160;
      else if(i == 2) dim = 80;
      else            dim = 50;

      uint8_t r = ((uint16_t)baseR * dim) / 255; 
      uint8_t g = ((uint16_t)baseG * dim) / 255;
      uint8_t b = ((uint16_t)baseB * dim) / 255;

      matrix.drawPixel(x, py, matrix.Color(r, g, b));
    }
  }
  matrix.show();
}

// VU
void drawVU(int vuHeight) {
  for(int x = 24; x < 32; x++) {
    for(int y = 0; y < vuHeight; y++){
      uint16_t color;
      if(y < 5)      color = matrix.Color(0, 255, 0);
      else if(y < 7) color = matrix.Color(255, 200, 0);
      else           color = matrix.Color(255, 0, 0);
      matrix.drawPixel(x, 7-y, color);
    }
  }
}

// 
void setup() {
  pinMode(8, INPUT_PULLUP);
  matrix.begin();
  matrix.setTextWrap(false);
  matrix.setBrightness(BRIGHTNESS);

  for(int i=0;i<32;i++){
    ledHeights[i] = 0;
    rainPos[i] = random(12);
    rainColorIndex[i] = random(6); 
  }

  lastAudioTime = millis();
  idleStartTime = millis(); 
  
  ADMUX = (1 << REFS0) | (1 << MUX2) | (1 << MUX0);
  ADCSRA = (1 << ADEN) | (1 << ADSC) | (1 << ADATE) | (1 << ADPS2) | (1 << ADPS0);

  // ADEN  = ADC päälle
  // ADSC  = käynnistä ensimmäinen konversio (free running alkaa)
  // ADATE = auto trigger (ADC pyörii automaattisesti)
  // ADPS2 + ADPS0 = prescaler 32 → 16MHz / 32 = 500kHz ADC clock

}
 
void loop() {
  bool current = digitalRead(8);

  // Napin painalluksen logiikka
  if(lastButtonState == HIGH && current == LOW){
    buttonPressTime = millis();
    longPressHandled = false;
    
    lastAudioTime = millis();
    if(idleMode) {
      idleMode = false;
      longPressHandled = true;
    }
  }

  // Pitkä painallus (vaihtaa näyttötilaa 0 -> 1 -> 2)
  if(current == LOW && !longPressHandled){
    unsigned long held = millis() - buttonPressTime;
    if(held >= HOLD_TIME){
      longPressHandled = true;
      displayMode++;
      if(displayMode > 2) displayMode = 0; 
    }
  }

  if(lastButtonState == LOW && current == HIGH){
    if(!longPressHandled){
      colorMode++;
      if(colorMode > 11) colorMode = 0;
    }
  }
  lastButtonState = current;

  // Väritilojen valinta
  switch(colorMode){
    case 0:  barColor = matrix.Color(255,120,0);   backgroundColor = 10;    break;
    case 1:  barColor = matrix.Color(50,255,50);   backgroundColor = 63500; break;
    case 2:  barColor = matrix.Color(0,255,255);   backgroundColor = 5;     break;
    case 3:  barColor = matrix.Color(0,255,0);     backgroundColor = 192;   break;
    case 4:  barColor = matrix.Color(255,0,255);   backgroundColor = 20;    break;
    case 5:  barColor = matrix.Color(255,255,0);   backgroundColor = 1000;  break;
    case 6:  barColor = matrix.Color(0,128,255);   backgroundColor = 30000; break;
    case 7:  barColor = matrix.Color(255,50,50);   backgroundColor = 2000;  break;
    case 8:  barColor = matrix.Color(180,0,255);   backgroundColor = 200;   break;
    case 9:  barColor = matrix.Color(0,255,120);   backgroundColor = 60;    break;
    case 10: barColor = matrix.Color(255,180,0);   backgroundColor = 120;   break;
    case 11: barColor = matrix.Color(0,60,255);    backgroundColor = 45000; break;
  }

  // Audion luku
  for(int i=0;i<SAMPLES;i++){
    while(!(ADCSRA & (1<<ADIF)));
    
    int value = ADC - 512;
    ADCSRA |= (1<<ADIF); 
    
    reaali[i] = value;
    imaginaari[i] = 0;
  }

  // FFT laskenta
  FFT.Windowing(reaali, SAMPLES, FFT_WIN_TYP_HAMMING, FFT_FORWARD);
  FFT.Compute(reaali, imaginaari, SAMPLES, FFT_FORWARD);
  FFT.ComplexToMagnitude(reaali, imaginaari, SAMPLES);

  // Äänenvoimakkuuden tason laskenta
  double energy = 0;
  for(int i=0;i<31;i++) energy += reaali[i];
  energy /= 64.0;

  if(energy > 12) {
    lastAudioTime = millis();
    idleMode = false;
  }

  if(millis() - lastAudioTime > 15000) {
    idleMode = true;
    idleStartTime = millis(); 
  }

  // idle mode
  if(idleMode){

    unsigned long t = millis() - idleStartTime;

    if(t < 15000){
      drawMatrixRain();
    }
    else if(t < 18000){
      drawSmile();
    }
    else{
      idleStartTime = millis(); // reset sykli
    }

    return;
  }

  matrix.fillScreen(backgroundColor);

  // Näyttötila 1: 24 palkkia + 8 palkin VU-mittari
  if(displayMode == 1){
    for(int i=0;i<24;i++){
      double val = reaali[i];
      if (val < 1.0) val = 1.0; 

      int newHeight = (int)(4*log10(val)-3.0);
      newHeight = constrain(newHeight,0,8);

      if(newHeight < ledHeights[i]) ledHeights[i]--;
      else ledHeights[i] = newHeight;

      for(int y=0;y<ledHeights[i];y++){
        matrix.drawPixel(i, 7-y, barColor);
      }
    }

    double vuEnergy = 0;
    for(int i=1;i<32;i++) vuEnergy += reaali[i];
    vuEnergy /= 31.0;

    int vuHeight = (int)(3.5 * log10(vuEnergy + 1.0) - 1.5);
    vuHeight = constrain(vuHeight, 0, 8);

    drawVU(vuHeight);
    matrix.show();
    return;
  }

  // Näyttötilat 0 ja 2: Täysi 32 palkin taajuuskorjain
  for(int i=0;i<32;i++){
    double val = reaali[i];
    if (val < 1.0) val = 1.0;  

    int newHeight = (int)(4*log10(val)-3.0);
    newHeight = constrain(newHeight,0,8);

    if(newHeight < ledHeights[i]) ledHeights[i]--;
    else ledHeights[i] = newHeight;

    for(int y=0;y<ledHeights[i];y++){
      if (displayMode == 0) {
        matrix.drawPixel(i, 7-y, barColor);
      } else if (displayMode == 2) {
        matrix.drawPixel(i, y, barColor);
      }
    }
  }

  matrix.show();
}