/*
  nixie tube volume display program for arduino nano

  reads position of ganged logarithmic volume pot and displays linear value (uses oversampling, a moving average, and hysteresis to prevent jumping back and forth between two values)
  gets codes from apple remote and controls motorized volume 
  to program, select board: Nano and processor: Atmega328P (old bootloader)

  Open the serial monitor before uploading the sketch if you get this error:
  avrdude: ser_open(): can't set com-state for "\\.\COM3"

  J. Scott
  last update: 11/30/2026
*/

#include <IRremote.h>
#include <RTClib.h>
#include "src/Oversample/Oversample.h"  // vendored copy, see src/Oversample/VENDORED.md

// ADC oversampler (14-bit readings from the 10-bit ADC)
Oversample * sampler;

// define RTC module
RTC_DS3231 rtc;

// should the program set the clock time to the compile time? 1 for yes, 0 for no
// the clock will be set every time the arduino boots, so this should be set to 0 long term
const int SET_TIME = 0;

// multiplexer input arduino output pins
const int TENS_A = 8;
const int TENS_B = 4;
const int TENS_C = 5;
const int TENS_D = 9;

const int ONES_A = 3;
const int ONES_B = 7;
const int ONES_C = 6;
const int ONES_D = 2;

// Volume PCB remote OFF/ON button input
const int IR = 12;
const int MOTOR_A = 10;
const int MOTOR_B = 11;

// ADC input pins
const int VOL_IN = A6;

// volume ADC count array that maps ADC counts to display numbers (due to logarithmic pot)

// 15 bit
//const int VOL_VALS[] = {0,32,96,128,160,224,256,288,352,384,416,480,512,544,608,640,672,736,768,800,864,896,928,992,1152,1312,1504,1664,1824,1984,2176,2336,2496,2656,2848,3008,3168,3328,3520,3680,3840,4000,4192,4352,4512,4672,4864,5024,5184,5344,5536,5696,5856,6016,6208,6368,6528,6688,6880,7040,7200,7360,7552,7712,7872,8352,8832,9280,9760,10240,10720,11168,11648,12128,12896,13664,14432,15200,15936,16704,17472,18240,19008,19776,20544,21312,22080,22816,23584,24352,25120,25888,26656,27424,28192,28960,29696,30464,31232,32000};

//14 bit
const int VOL_VALS[] = {0,16,48,64,80,112,128,144,176,192,208,240,256,272,304,320,336,368,384,400,432,448,464,496,576,656,752,832,912,992,1088,1168,1248,1328,1424,1504,1584,1664,1760,1840,1920,2000,2096,2176,2256,2336,2432,2512,2592,2672,2768,2848,2928,3008,3104,3184,3264,3344,3440,3520,3600,3680,3776,3856,3936,4176,4416,4640,4880,5120,5360,5584,5824,6064,6448,6832,7216,7600,7968,8352,8736,9120,9504,9888,10272,10656,11040,11408,11792,12176,12560,12944,13328,13712,14096,14480,14848,15232,15616,16000};

//16 bit
//const unsigned int VOL_VALS[] = {0,64,192,256,320,448,512,576,704,768,832,960,1024,1088,1216,1280,1344,1472,1536,1600,1728,1792,1856,1984,2304,2624,3008,3328,3648,3968,4352,4672,4992,5312,5696,6016,6336,6656,7040,7360,7680,8000,8384,8704,9024,9344,9728,10048,10368,10688,11072,11392,11712,12032,12416,12736,13056,13376,13760,14080,14400,14720,15104,15424,15744,16704,17664,18560,19520,20480,21440,22336,23296,24256,25792,27328,28864,30400,31872,33408,34944,36480,38016,39552,41088,42624,44160,45632,47168,48704,50240,51776,53312,54848,56384,57920,59392,60928,62464,64000,65535};

//12 bit
//const int VOL_VALS[] = {0,4,12,16,20,28,32,36,44,48,52,60,64,68,76,80,84,92,96,100,108,112,116,124,144,164,188,208,228,248,272,292,312,332,356,376,396,416,440,460,480,500,524,544,564,584,608,628,648,668,692,712,732,752,776,796,816,836,860,880,900,920,944,964,984,1044,1104,1160,1220,1280,1340,1396,1456,1516,1612,1708,1804,1900,1992,2088,2184,2280,2376,2472,2568,2664,2760,2852,2948,3044,3140,3236,3332,3428,3524,3620,3712,3808,3904,4000,4096};

//10 bit
//const int VOL_VALS[] = {0, 1, 3, 4, 5, 7, 8, 9, 11, 12, 13, 15, 16, 17, 19, 20, 21, 23, 24, 25, 27, 28, 29, 31, 36, 41, 47, 52, 57, 62, 68, 73, 78, 83, 89, 94, 99, 104, 110, 115, 120, 125, 131, 136, 141, 146, 152, 157, 162, 167, 173, 178, 183, 188, 194, 199, 204, 209, 215, 220, 225, 230, 236, 241, 246, 261, 276, 290, 305, 320, 335, 349, 364, 379, 403, 427, 451, 475, 498, 522, 546, 570, 594, 618, 642, 666, 690, 713, 737, 761, 785, 809, 833, 857, 881, 905, 928, 952, 976, 1000, 1024};

//old
//const int VOL_VALS[] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30, 32, 34, 36, 38, 40, 42, 44, 46, 48, 50, 52, 54, 57, 62, 68, 73, 78, 83, 89, 94, 99, 104, 110, 115, 120, 125, 131, 136, 141, 146, 152, 157, 162, 167, 173, 178, 183, 188, 194, 199, 204, 209, 215, 220, 225, 230, 236, 241, 246, 261, 276, 290, 305, 320, 335, 349, 364, 379, 403, 427, 451, 475, 498, 522, 546, 570, 594, 618, 642, 666, 690, 713, 737, 761, 785, 809, 833, 857, 881, 905, 928, 952, 976, 1000, 1024};
//const int VOL_VALS[] = {0,2,4,6,8,10,12,14,16,18,20,22,24,26,28,30,35,40,45,50,55,60,65,70,75,80,85,90,95,100,105,110,115,120,125,130,135,140,145,150,155,160,165,170,175,180,185,190,195,200,205,210,215,220,225,230,235,240,245,260,275,290,305,320,335,350,365,380,400,420,440,460,480,500,520,540,560,580,600,620,640,660,680,700,720,740,760,780,800,820,840,860,880,900,920,940,960,980,1000,1024};

const int NUM_VALS = sizeof(VOL_VALS) / sizeof(VOL_VALS[0]);

// hysteresis margin = step width / HYST_DIV, but never less than HYST_MIN counts (14-bit counts)
const int HYST_DIV = 3;
const int HYST_MIN = 6;

// moving-average weight for new readings = 1 / 2^FILTER_SHIFT.
// 0 = no filter (hysteresis alone handles bounce), 2 = 1/4 weight, 3 = 1/8 weight
const int FILTER_SHIFT = 2;

// filter bypass: if a new reading differs from the filtered value by more than this
// many 14-bit counts, skip the filter (knob is moving). keep it above the noise level.
const int FAST_THRESH = 16;

// 1 = print raw/filtered readings and display number over serial (115200 baud) for tuning
const int DEBUG_ADC = 0;

// returns display number n such that VOL_VALS[n] <= rdg < VOL_VALS[n+1]
int findIndex(long rdg) {
  int n;
  for (n = 0; n < NUM_VALS; n++) {
    if (VOL_VALS[n] > rdg) break;
  }
  n -= 1;
  if (n < 0) n = 0;
  if (n > NUM_VALS - 1) n = NUM_VALS - 1;
  return n;
}

// true if rdg has left step n's band by more than the hysteresis margin
bool outsideBand(long rdg, int n) {
  long lo = VOL_VALS[n];
  long hi = (n < NUM_VALS - 1) ? VOL_VALS[n + 1] : 32767;
  long step = (n < NUM_VALS - 1) ? (hi - lo) : (lo - VOL_VALS[n - 1]);
  long h = step / HYST_DIV;
  if (h < HYST_MIN) h = HYST_MIN;
  return (rdg < lo - h) || (rdg >= hi + h);
}

// declare time constants
const int MOTOR_MS = 20;       // motor run time (ms) for a single remote button press -- the resolution of one press
const int MOTOR_HOLD_MS = 130; // motor run time (ms) after each repeat code while a button is held. must be longer than
                               // the remote's repeat interval (~108 ms) so the motor runs continuously instead of in bursts

// how many repeats of menu button before entering fun mode
const int FUN_COUNTS = 15;

// apple remote IR codes
const long UP_BTN = 0xDE0B87EE;
const long DOWN_BTN = 0xDE0D87EE;
const int REP_BTN = 0x0;
const long MENU_BTN = 0xDE0287EE;
const long PLAY_BTN1 = 0xDE5E87EE;
const long PLAY_BTN2 = 0xDE0487EE;
const long CENTER_BTN1 = 0xDE5D87EE;
const long CENTER_BTN2 = 0xDE0487EE;
const long RIGHT_BTN = 0xDE0787EE;
const long LEFT_BTN = 0xDE0887EE;

// times (ms) for clock display state machine
const int MIN_HR_MILS = 1300;    // time btwn displaying minute and hour
const int DIGIT_MILS = 1300;    // time hr/min will display
const int HR_MIN_MILS = 200;    // time btwn displaying hour and minute

// configure arduino IO
void setup() {

  // initialize sampler
  sampler = new Oversample(VOL_IN, 13);  // 13-bit chunks (64 conversions); 4 chunks are summed into a 14-bit reading
  // the library sets the ADC prescaler to 16 (1 MHz ADC clock), which exceeds the
  // 50-200 kHz range the ATmega328P needs for full 10-bit accuracy. restore 128 (125 kHz).
  sampler->setPrescaler(7);

  // declare the multiplexer pins as output
  pinMode(TENS_A, OUTPUT);
  pinMode(TENS_B, OUTPUT);
  pinMode(TENS_C, OUTPUT);
  pinMode(TENS_D, OUTPUT);

  pinMode(ONES_A, OUTPUT);
  pinMode(ONES_B, OUTPUT);
  pinMode(ONES_C, OUTPUT);
  pinMode(ONES_D, OUTPUT);

  // set display to blank
  digitalWrite(TENS_A, HIGH);
  digitalWrite(TENS_B, HIGH);
  digitalWrite(TENS_C, HIGH);
  digitalWrite(TENS_D, HIGH);

  digitalWrite(ONES_A, HIGH);
  digitalWrite(ONES_B, HIGH);
  digitalWrite(ONES_C, HIGH);
  digitalWrite(ONES_D, HIGH);

  //analogReference(INTERNAL);

  // initialize serial for debug
  Serial.begin(115200);

  // initialize IR receiver
  IrReceiver.begin(IR, DISABLE_LED_FEEDBACK);

  // set motor control pins low
  pinMode(MOTOR_A ,OUTPUT);
  pinMode(MOTOR_B ,OUTPUT);
  digitalWrite(MOTOR_A, LOW);
  digitalWrite(MOTOR_B, LOW);

  // initialize RTC
  rtc.begin();

  // set clock
  if (SET_TIME) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

void loop() {

  // initialize variables
  long reading = 0;               // filtered volume pot ADC reading (14-bit)
  int oldj = 200;                 // last displayed volume number - set to impossible value at first to force display update
  int upd = 1;                    // force volume display redraw flag
  
  long lastCode;                  // last IR code received
  long code;                      // current IR code
  long milliCount = 0;            // millisecond counter for stopping vol motor if remote codes stop coming in 
  unsigned int motorTimeout = MOTOR_MS;  // how long the motor runs after the last IR code (MOTOR_MS or MOTOR_HOLD_MS)
  int funCount = 0;               // fun button repeat counter (must hold down a button to enter fun mode)
  
  int clockCount;                 // millisecond counter for timing clock display
  int clockMode = 0;              // clock mode flag
  int millisNow;                  // var for capturing current millisecond timer value
  int hr;                         // variable for storing hour so we can convert it from 24 hr to 12 hr mode

  // vars below convert clock time constants into accumulating time for state machine
  int clockTime1 = MIN_HR_MILS;                                    
  int clockTime2 = MIN_HR_MILS + DIGIT_MILS;
  int clockTime3 = MIN_HR_MILS + DIGIT_MILS + HR_MIN_MILS;
  int clockTime4 = MIN_HR_MILS + DIGIT_MILS + HR_MIN_MILS + DIGIT_MILS;

  // display all numbers quickly (for fun! and to prevent cathode poisoning)
  for (int i = 0; i < 10; i++)
  {
    dispNum(i * 11, 1);
    delay(120);
  }
  dispBlank();
  delay(50);

  // I don't know why the hell this is necessary but the first 1000 readings are garbage. They ramp up from zero to the proper value, no matter what.
  for (int l = 0; l < 1000; l++) {
    analogRead(VOL_IN);
    delayMicroseconds(100);
  }

  // sliding window of the last 4 13-bit chunks (256 conversions total). summing them and
  // shifting right by 1 gives a 14-bit reading that updates every chunk (~7 ms) instead of every ~27 ms
  const int NUM_CHUNKS = 4;
  long chunks[NUM_CHUNKS];
  long chunkSum = 0;
  int chunkPos = 0;
  for (int c = 0; c < NUM_CHUNKS; c++) {
    chunks[c] = sampler->readDecimated();
    chunkSum += chunks[c];
  }

  // EMA filter state (fixed point). Seed with the first reading.
  long filtAcc = (chunkSum >> 1) << FILTER_SHIFT;
  int dispIdx = -1;               // currently displayed volume number (-1 = none yet)

  // main loop
  while (1) {

    // read one new 13-bit chunk (64 conversions, ~7 ms), replace the oldest in the window
    long chunk = sampler->readDecimated();
    chunkSum += chunk - chunks[chunkPos];
    chunks[chunkPos] = chunk;
    chunkPos = (chunkPos + 1) % NUM_CHUNKS;
    long raw = chunkSum >> 1;     // 14-bit reading over the last 256 conversions

    // adaptive exponential moving average: smooth small changes (noise),
    // but jump straight to the new value when the knob is moving
    long diff = raw - (filtAcc >> FILTER_SHIFT);
    if (diff > FAST_THRESH || diff < -FAST_THRESH) {
      filtAcc = raw << FILTER_SHIFT;
    } else {
      filtAcc += diff;
    }
    reading = filtAcc >> FILTER_SHIFT;

    // force a redraw when requested elsewhere (clock mode exit, fun mode)
    if (upd) {
      dispIdx = -1;
      upd = 0;
    }

    // hysteresis: only recompute the index if the reading leaves the
    // current step's band, widened by a margin on both sides
    if (dispIdx < 0 || outsideBand(reading, dispIdx)) {
      int newIdx = findIndex(reading);
      if (newIdx != dispIdx) {
        dispIdx = newIdx;
        oldj = 200;               // mark display as stale
      }
    }

    if (oldj != dispIdx && !clockMode) {
      dispNum(dispIdx, 1);
      oldj = dispIdx;
    }

    if (DEBUG_ADC) {
      Serial.print(raw);
      Serial.print('\t');
      Serial.print(reading);
      Serial.print('\t');
      Serial.println(dispIdx);
    }

    // check for remote codes and act accordingly
    if (IrReceiver.decode()) {
      milliCount = millis();
      code = IrReceiver.decodedIRData.decodedRawData;
      if (code == PLAY_BTN2 && (lastCode == PLAY_BTN1 || lastCode == CENTER_BTN1)) {
        // play and center buttons send a second code (0xDE0487EE) right after the first one.
        // ignore it so lastCode stays PLAY_BTN1 and the repeat codes still count toward fun mode.
        // (the old slower loop usually missed this second code, which hid the bug)
      }
      else if (code != REP_BTN) {
        lastCode = code;
        if (code == PLAY_BTN1) {
          funCount = 0;                   // new press: start counting repeats from zero
        }
      }
      else {
        if (lastCode == UP_BTN) {
          goUp();
          motorTimeout = MOTOR_HOLD_MS;   // button held: keep running until repeats stop
        }
        if (lastCode == DOWN_BTN) {
          goDown();
          motorTimeout = MOTOR_HOLD_MS;
        }
        if (lastCode == PLAY_BTN1) {
          funCount += 1;
          if (funCount == FUN_COUNTS) {
            funCount = 0;
            funDisp();
            oldj = 200; // force a vol display update
            upd = 1;
          }
        }
      }
      if(code == UP_BTN) {
        goUp();
        motorTimeout = MOTOR_MS;          // single press: short burst
      }
      if(code == DOWN_BTN) {
        goDown();
        motorTimeout = MOTOR_MS;
      }
      if(code == MENU_BTN) {
        if (clockMode) {
          clockMode = 0;
          oldj = 200; // force a vol display update
          upd = 1;
        }
        else {
          clockMode = 1;
          clockCount = millis();  
        }          
      }
      IrReceiver.resume();
    }

    // stop motor if we haven't received an IR code
    if (millis() - milliCount > motorTimeout) {
      stopMotor();
    }

    // state machine for displaying hours and minutes
    if (clockMode) {
      DateTime now = rtc.now();   // only read the RTC (I2C) when it's needed
      millisNow = millis() - clockCount;
      if (millisNow < clockTime1) {
        dispBlank();
      }
      if (millisNow > clockTime1 && millisNow < clockTime2) {
        // convert 24 hr time to 12 hr time
        hr = now.hour();
        if (hr > 12)
          hr = hr - 12;
        if (hr == 0)
          hr = 12;
        dispNum(hr, 0);
      }
      if (millisNow > clockTime2 && millisNow < clockTime3) {
        dispBlank();
      }
      if (millisNow > clockTime3 && millisNow < clockTime4) {
        dispNum(now.minute(), 1);
      }
      if (millisNow > clockTime4) {
        clockCount = millis();
      }
    }

  } // main loop
} // void loop

// tell the motor to go up
void goUp() {
  digitalWrite(MOTOR_A, HIGH); 
  digitalWrite(MOTOR_B, LOW); 
}

// tell the motor to go down
void goDown() {
  digitalWrite(MOTOR_B, HIGH);
  digitalWrite(MOTOR_A, LOW); 
}

// stop the motor
void stopMotor() {  
  digitalWrite(MOTOR_A, LOW); 
  digitalWrite(MOTOR_B, LOW); 
}

// blank display
void dispBlank () {
  digitalWrite(TENS_A, HIGH);
  digitalWrite(TENS_B, HIGH);
  digitalWrite(TENS_C, HIGH);
  digitalWrite(TENS_D, HIGH);

  digitalWrite(ONES_A, HIGH);
  digitalWrite(ONES_B, HIGH);
  digitalWrite(ONES_C, HIGH);
  digitalWrite(ONES_D, HIGH);
}

// display given number
void dispNum (int num, int dispZero) {

  // get ones and tens digits
  int tens = num / 10;
  int ones = num % 10;

  // map display number to multiplexer codes
  if (dispZero || tens > 0) {
    switch (tens) {
      case 0:
        dispOut(3, 10);
        break;
      case 1:
        dispOut(7, 10);
        break;
      case 2:
        dispOut(4, 10);
        break;
      case 3:
        dispOut(2, 10);
        break;
      case 4:
        dispOut(9, 10);
        break;
      case 5:
        dispOut(0, 10);
        break;
      case 6:
        dispOut(5, 10);
        break;
      case 7:
        dispOut(1, 10);
        break;
      case 8:
        dispOut(6, 10);
        break;
      case 9:
        dispOut(8, 10);
        break;
    }
  }

  switch (ones) {
    case 0:
      dispOut(8, 1);
      break;
    case 1:
      dispOut(2, 1);
      break;
    case 2:
      dispOut(3, 1);
      break;
    case 3:
      dispOut(1, 1);
      break;
    case 4:
      dispOut(0, 1);
      break;
    case 5:
      dispOut(4, 1);
      break;
    case 6:
      dispOut(7, 1);
      break;
    case 7:
      dispOut(6, 1);
      break;
    case 8:
      dispOut(9, 1);
      break;
    case 9:
      dispOut(5, 1);
      break;
  }
}

// display given digits
void dispOut (int num, int digit) {

  // multiplexer inputs for tens digit
  int a = TENS_A;
  int b = TENS_B;
  int c = TENS_C;
  int d = TENS_D;

  // multiplexer inputs for ones digit
  if (digit == 1) {
    a = ONES_A;
    b = ONES_B;
    c = ONES_C;
    d = ONES_D;
  }

  // write multiplexer inputs
  switch (num) {
    case 0:
      digitalWrite(a, LOW); //0
      digitalWrite(b, LOW);
      digitalWrite(c, LOW);
      digitalWrite(d, LOW);
      break;
    case 1:
      digitalWrite(a, HIGH); //1
      digitalWrite(b, LOW);
      digitalWrite(c, LOW);
      digitalWrite(d, LOW);
      break;
    case 2:
      digitalWrite(a, LOW); //2
      digitalWrite(b, HIGH);
      digitalWrite(c, LOW);
      digitalWrite(d, LOW);
      break;
    case 3:
      digitalWrite(a, HIGH); //3
      digitalWrite(b, HIGH);
      digitalWrite(c, LOW);
      digitalWrite(d, LOW);
      break;
    case 4:
      digitalWrite(a, LOW); //4
      digitalWrite(b, LOW);
      digitalWrite(c, HIGH);
      digitalWrite(d, LOW);
      break;
    case 5:
      digitalWrite(a, HIGH); //5
      digitalWrite(b, LOW);
      digitalWrite(c, HIGH);
      digitalWrite(d, LOW);
      break;
    case 6:
      digitalWrite(a, LOW); //6
      digitalWrite(b, HIGH);
      digitalWrite(c, HIGH);
      digitalWrite(d, LOW);
      break;
    case 7:
      digitalWrite(a, HIGH); //7
      digitalWrite(b, HIGH);
      digitalWrite(c, HIGH);
      digitalWrite(d, LOW);
      break;
    case 8:
      digitalWrite(a, LOW); //8
      digitalWrite(b, LOW);
      digitalWrite(c, LOW);
      digitalWrite(d, HIGH);
      break;
    case 9:
      digitalWrite(a, HIGH); //9
      digitalWrite(b, LOW);
      digitalWrite(c, LOW);
      digitalWrite(d, HIGH);
      break;
  }
}

// do a fun display!
int funDisp() {
  int i;
  int dly = 1300;
  int randoNums = 15;
  int randoDly = 50;
  
  for (i=0; i < randoNums; i++) {
    dispNum(random(100), 1);
    delay(randoDly);
  }
  
  dispBlank();
  delay(dly*2);
  dispNum(4, 0);
  delay(dly);
  dispNum(8, 0);
  delay(dly);
  dispNum(15, 1);
  delay(dly);
  dispNum(16, 1);
  delay(dly);
  dispNum(23, 1);
  delay(dly);
  dispNum(42, 1);
  
  delay(dly);
  for (i=0; i < randoNums; i++) {
    dispNum(random(100), 1);
    delay(randoDly);
  }

  dispBlank();
  delay(dly);
}
