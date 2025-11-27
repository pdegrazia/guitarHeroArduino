#include <FastLED.h>
#include <MD_Parola.h>
#include <MD_MAX72XX.h>
#include <SPI.h>

//LED Strips
#define NUM_STRIPS 1
#define NUM_LEDS_PER_STRIP 20
#define NUM_LEDS NUM_LEDS_PER_STRIP* NUM_STRIPS

//LED Matrix
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define DATA_PIN    23
#define CS_PIN      5
#define CLK_PIN     18
MD_Parola display = MD_Parola(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

// LED Strips
const int STRIP_ONE_PIN = 12;
const int STRIP_TWO_PIN = 14;
const int STRIP_THREE_PIN = 27;
const int STRIP_FOUR_PIN = 26;

//LIVES
const int LIVES_PIN = 32;

CRGB stripOne[20];
CRGB stripTwo[20];
CRGB stripThree[20];
CRGB stripFour[20];
CRGB livesStrip[3];

const int numRows = 4;
const int numCols = 20;
int positionArray[numRows][numCols] = {0};

//game settings
unsigned long lastUpdate = 0;
unsigned long spawnTimer = 0;
unsigned long interval = 200; // 200 milliseconds
unsigned long spawnInterval = 2000;
int score = 0;
int lives = 3;
unsigned long clickTimer = 0;
unsigned long gameOverStartTime = 0;
unsigned int spawnNumber = 0;

//buttons
const int buttonPins[4] = {16, 17, 25, 21}; // Adjust pins as needed
const int startButtonPin = 15; // New start button
bool buttonJustPressed[4] = {false, false, false, false};
bool buttonStates[4] = {1, 1, 1, 1};
bool lastButtonStates[4] = {false, false, false, false};

char scoreStr[8];

int currentButtonState = 1;

const int tolerance = 100;

unsigned long gracePeriod = 200; // milliseconds
unsigned long graceStartTime[4] = {0, 0, 0, 0};
bool graceActive[4] = {false, false, false, false};
bool graceHitRegistered[4] = {false, false, false, false};

const unsigned long holdThreshold = 400; // 2 seconds
unsigned long buttonHoldStart[4] = {0, 0, 0, 0};
bool buttonHeldTooLong[4] = {false, false, false, false};

//melody
// notes
int melody[] = {
  262, 196, 196, 220, 196, 0, 247, 262
};

// note durations: 4 = quarter note, 8 = eighth note, etc.:
int noteDurations[] = {
  4, 8, 8, 4, 4, 4, 4, 4
};

const int BUZZER_PIN = 13;

bool hasMelodyPlayed = false;

enum GameState { WAITING, COUNTDOWN, PLAYING , GAME_OVER};
GameState gameState = WAITING;

unsigned long countdownStartTime = 0;
int countdownStep = 0;

void playBeep(int frequency = 1000, int duration = 100) {
  tone(BUZZER_PIN, frequency, duration);
}

void flashAllStrips(CRGB color, int brightness = 255) {
  fill_solid(stripOne, numCols, color);
  fill_solid(stripTwo, numCols, color);
  fill_solid(stripThree, numCols, color);
  fill_solid(stripFour, numCols, color);
  FastLED.setBrightness(brightness);
  FastLED.show();
}

void setup() {
  //comment out when done with development, this is slowing down execution
  // Serial.begin(9600);

  for (int i = 0; i < 4; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  pinMode(startButtonPin, INPUT_PULLUP);
  
  randomSeed(analogRead(0)); // Seed randomness

  //LED Strips  
  FastLED.addLeds<NEOPIXEL, STRIP_ONE_PIN>(stripOne, 0, NUM_LEDS_PER_STRIP);
  FastLED.addLeds<NEOPIXEL, STRIP_TWO_PIN>(stripTwo, 0, NUM_LEDS_PER_STRIP);
  FastLED.addLeds<NEOPIXEL, STRIP_THREE_PIN>(stripThree, 0, NUM_LEDS_PER_STRIP);
  FastLED.addLeds<NEOPIXEL, STRIP_FOUR_PIN>(stripFour, 0, NUM_LEDS_PER_STRIP);

  //Lives Strip
  FastLED.addLeds<NEOPIXEL, LIVES_PIN>(livesStrip, 0, 3);

  //LED Matrix
  display.begin();
  display.setIntensity(5); // Brightness 0–15
  display.displayClear();
  display.setTextAlignment(PA_CENTER);
  display.setSpeed(50);
  display.setPause(0);

  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  display.displayAnimate();

  for (int i = 0; i < 4; i++) {
    bool isPressed = digitalRead(buttonPins[i]) == LOW;

    if (isPressed) {
      if (buttonHoldStart[i] == 0) {
        buttonHoldStart[i] = millis(); // Start timing
      } else if (!buttonHeldTooLong[i] && millis() - buttonHoldStart[i] > holdThreshold) {
        // Held too long — penalize
        buttonHeldTooLong[i] = true;
        lives--;
        tone(BUZZER_PIN, 200); // 1 kHz tone
        delay(30);
        noTone(BUZZER_PIN);


        fill_solid(livesStrip, 3, CRGB::Black);
        fill_solid(livesStrip, lives, CRGB::White);
        FastLED.show();

        if (lives <= 0) {
          gameState = GAME_OVER;
          interval = 200;
          spawnInterval = 2000;
          gameOverStartTime = millis();
          fill_solid(stripOne, numCols, CRGB::Black);
          fill_solid(stripTwo, numCols, CRGB::Black);
          fill_solid(stripThree, numCols, CRGB::Black);
          fill_solid(stripFour, numCols, CRGB::Black);
          FastLED.show();
        }
      }
    } else {
      // Button released — reset tracking
      buttonHoldStart[i] = 0;
      buttonHeldTooLong[i] = false;
    }
  }


  if (gameState == WAITING) {
    if (display.displayAnimate()) {
      display.displayScroll("Press button to start", PA_LEFT, PA_SCROLL_LEFT, 100);
    }
    if (digitalRead(startButtonPin) == LOW) {
      gameState = COUNTDOWN;
      countdownStartTime = millis();
      countdownStep = 0;
      display.displayClear();
      display.displayText("READY???", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    }
    return;
  }

  if (gameState == COUNTDOWN) {
    unsigned long elapsed = millis() - countdownStartTime;

    if (elapsed > 1000 && countdownStep == 0) {
      display.displayClear();
      display.displayText("1", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
      playBeep(880, 100);
      flashAllStrips(CRGB::Red);
      countdownStep++;
      countdownStartTime = millis();
    } else if (elapsed > 1000 && countdownStep == 1) {
      display.displayClear();
      display.displayText("2", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
      playBeep(988, 100);
      flashAllStrips(CRGB::Orange);
      countdownStep++;
      countdownStartTime = millis();
    } else if (elapsed > 1000 && countdownStep == 2) {
      display.displayClear();
      display.displayText("3", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
      playBeep(1047, 100);
      flashAllStrips(CRGB::Yellow);
      countdownStep++;
      countdownStartTime = millis();
    } else if (elapsed > 1000 && countdownStep == 3) {
      display.displayClear();
      display.displayText("GO!!!", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
      playBeep(1319, 300);
      flashAllStrips(CRGB::Green);
      countdownStep++;
      countdownStartTime = millis();
    } else if (elapsed > 1000 && countdownStep == 4) {
      gameState = PLAYING;
      score = 0;
      lives = 3;
      interval = 200;
      spawnInterval = 2000;

      // Clear matrix and strips
      display.displayClear();
      sprintf(scoreStr, "%d", score);
      display.print(scoreStr);

      for (int r = 0; r < numRows; r++) {
        for (int c = 0; c < numCols; c++) {
          positionArray[r][c] = 0;
        }
      }
      fill_solid(stripOne, numCols, CRGB::Black);
      fill_solid(stripTwo, numCols, CRGB::Black);
      fill_solid(stripThree, numCols, CRGB::Black);
      fill_solid(stripFour, numCols, CRGB::Black);
      fill_solid(livesStrip, 3, CRGB::White);
      FastLED.show();
    }
  }
 
  if (gameState== PLAYING) {
    if (millis() - lastUpdate >= interval) {
      tone(BUZZER_PIN, 1000); // 1 kHz tone
      delay(30);
      noTone(BUZZER_PIN);

      lastUpdate = millis();

      // Step 1: Move all 1s one step to the right
      for (int r = 0; r < numRows; r++) {
        for (int c = numCols - 1; c >= 0; c--) {
          if (positionArray[r][c] == 1) {
            positionArray[r][c] = 0;
            if (c + 1 < numCols) {
              positionArray[r][c + 1] = 1;
            }
          }
        }

      //I am not sure this grace period is actually doing anything...
      for (int r = 0; r < numRows; r++) {
        if (positionArray[r][numCols - 1] == 1 && !graceActive[r]) {
          graceActive[r] = true;
          graceStartTime[r] = millis();
          graceHitRegistered[r] = false;
        }
      }

      // Step 2: Fade all LEDs slightly
      for (int i = 0; i < numCols; i++) {
        stripOne[i].fadeToBlackBy(70);
        stripTwo[i].fadeToBlackBy(80);
        stripThree[i].fadeToBlackBy(90);
        stripFour[i].fadeToBlackBy(100);
      }

      // Step 3: Light up current positions brightly
      for (int r = 0; r < numRows; r++) {
        for (int c = numCols - 1; c >= 0; c--) {
          if (positionArray[r][c] == 1) {
            if (r == 0) stripOne[c] = CRGB::Red;
            if (r == 1) stripTwo[c] = CRGB::Green;
            if (r == 2) stripThree[c] = CRGB::Blue;
            if (r == 3) stripFour[c] = CRGB::Yellow;
          } 
        }
      }
      FastLED.show();
      }
    }

    for (int r = 0; r < numRows; r++) {
      if (graceActive[r]) {
        if (millis() - graceStartTime[r] <= gracePeriod) {
          if (digitalRead(buttonPins[r]) == LOW && !graceHitRegistered[r]) {
            // Register hit
            score++;
            sprintf(scoreStr, "%d", score);
            display.displayClear();
            display.print(scoreStr);
            positionArray[r][numCols - 1] = 0;
            graceHitRegistered[r] = true;
            graceActive[r] = false;
            tone(BUZZER_PIN, 2000); // 1 kHz tone
            delay(30);
            noTone(BUZZER_PIN);
            if (score > 0 && score % 3 == 0) {
              interval = interval - 5;
              gracePeriod = interval;
              spawnInterval = spawnInterval - 100;
            }
            // if (score > 0 && score % 3 == 0) {
              
            // }
            if (score == 20) {
              spawnNumber = 1;
            }
          }
        } else {
          // Grace expired
          if (!graceHitRegistered[r]) {
            tone(BUZZER_PIN, 200); // 1 kHz tone
            delay(30);
            noTone(BUZZER_PIN);
            
            lives--;
            positionArray[r][numCols - 1] = 0;
            fill_solid(livesStrip, 3, CRGB::Black);
            fill_solid(livesStrip, lives, CRGB::White);
            FastLED.show();

            if (lives <= 0 && gameState == PLAYING) {
              gameState = GAME_OVER;
              interval = 200;
              spawnInterval = 2000;
              gracePeriod = 200;
            }
          }
          graceActive[r] = false;
        }
      }
    }

    if (millis() - spawnTimer > spawnInterval){
      spawnTimer = millis();
      int row;
      for (int rowToSpawn = 0; rowToSpawn<=spawnNumber; rowToSpawn++){
        row = random(0, numRows);
        if (positionArray[row][0] == 0) {
          positionArray[row][0] = 1;
        }  
      }
    }
  }

  if (gameState == GAME_OVER){
        fill_solid(stripOne, numCols, CRGB::Black);
        fill_solid(stripTwo, numCols, CRGB::Black);
        fill_solid(stripThree, numCols, CRGB::Black);
        fill_solid(stripFour, numCols, CRGB::Black);
        FastLED.show();

        sprintf(scoreStr, "%d", score);
        display.displayText(scoreStr, PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);

        if (!hasMelodyPlayed){
          for (int thisNote = 0; thisNote < 8; thisNote++) {

            // to calculate the note duration, take one second divided by the note type.

            //e.g. quarter note = 1000 / 4, eighth note = 1000/8, etc.

            int noteDuration = 1000 / noteDurations[thisNote];

            tone(BUZZER_PIN, melody[thisNote], noteDuration);

            // to distinguish the notes, set a minimum time between them.

            // the note's duration + 30% seems to work well:

            int pauseBetweenNotes = noteDuration * 1.30;

            delay(pauseBetweenNotes);

            // stop the tone playing:

            noTone(8);

          }
          hasMelodyPlayed = true;
        }

        if (digitalRead(startButtonPin) == LOW) {
          gameState = WAITING;
          hasMelodyPlayed = false;
        }
  }
}
