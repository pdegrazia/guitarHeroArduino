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
bool gameOver = false;
bool gameStarted = false;
unsigned long clickTimer = 0;
unsigned long gameOverStartTime = 0;

//buttons
const int buttonPins[4] = {16, 17, 25, 21}; // Adjust pins as needed
const int startButtonPin = 15; // New start button
bool buttonJustPressed[4] = {false, false, false, false};
bool buttonStates[4] = {1, 1, 1, 1};
bool lastButtonStates[4] = {false, false, false, false};

char scoreStr[8];

int currentButtonState = 1;

const int tolerance = 100;

void setup() {
  //remove when done with development, this is slowing down execution
  Serial.begin(9600);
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
}

void loop() {
  display.displayAnimate();

  if (!gameStarted) {
    if (display.displayAnimate()) {
    // Scroll finished — restart it
      display.displayScroll("Press button to start", PA_LEFT, PA_SCROLL_LEFT, 100);
    }
    if (digitalRead(startButtonPin) == LOW) {
      gameStarted = true;
      gameOver = false;
      score = 0;
      lives = 3;
      display.displayClear();
      display.setTextAlignment(PA_CENTER);
      sprintf(scoreStr, "%d", score);
      display.displayClear();
      display.print(scoreStr);

      // Clear matrix and LEDs
      for (int r = 0; r < numRows; r++) {
        for (int c = 0; c < numCols; c++) {
          positionArray[r][c] = 0;
        }
      }
      fill_solid(stripOne, numCols, CRGB::Black);
      fill_solid(stripTwo, numCols, CRGB::Black);
      fill_solid(stripThree, numCols, CRGB::Black);
      fill_solid(stripFour, numCols, CRGB::Black);

      //fill lives stip too
      fill_solid(livesStrip, 3, CRGB::White);
      FastLED.show();

      // Serial.println("Game started!");
    }
    return;
  }

  if (gameStarted && !gameOver) {
    if (millis() - lastUpdate >= interval) {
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
      // if (positionArray[r][numCols - 2] == 1){
      //   lastButtonStates[r] = digitalRead(buttonPins[r]);
      // }

      if (positionArray[r][numCols - 1] == 1) {
        clickTimer = millis();
        while (millis() - clickTimer < interval + tolerance) {
          buttonStates[r] = digitalRead(buttonPins[r]);
          if(buttonStates[r] == 0){
              // Serial.print("printing last button state for button: ");
              // Serial.println(r);
              // Serial.println(lastButtonStates[r]);
              // Serial.println("Button Pressed, exit while loop");
              buttonJustPressed[r]=true;
              break;
          } else {
            buttonJustPressed[r]=false;
          }
        }

        if (buttonJustPressed[r]) {
          score++;
          sprintf(scoreStr, "%d", score);
          display.displayClear();
          display.print(scoreStr);
          // Serial.print("Hit! Score: ");
          // Serial.println(score);
          positionArray[r][numCols - 1] = 0;
          buttonJustPressed[r] = false;          
          if (score > 0 && score % 3 == 0) {
            interval = interval-5;
            spawnInterval = spawnInterval - 200;
          }
        } else {
          lives--;
          // Serial.print("Miss! Lives left: ");
          // Serial.println(lives);
          positionArray[r][numCols - 1] = 0;
          fill_solid(livesStrip, 3, CRGB::Black);
          fill_solid(livesStrip, lives, CRGB::White);
          FastLED.show();
          
          if (lives <= 0) {
            gameOver = true;
            gameStarted = false;
            interval = 200;
            spawnInterval = 2000;
            gameOverStartTime = millis();
            // Serial.println("GAME OVER! Press start to play again.");
            fill_solid(stripOne, numCols, CRGB::Black);
            fill_solid(stripTwo, numCols, CRGB::Black);
            fill_solid(stripThree, numCols, CRGB::Black);
            fill_solid(stripFour, numCols, CRGB::Black);
            FastLED.show();
          }
        }
      } else {
        lastButtonStates[r] = digitalRead(buttonPins[r]);
      }
    }

    if (millis() - spawnTimer > spawnInterval){
      spawnTimer = millis();
      int row = random(0, numRows);
      if (positionArray[row][0] == 0) {
        positionArray[row][0] = 1;
      }
    }
  }

  //this doesn't work...
  //logic when game over
  //display game over message plus score, alternating
  // if (gameOver) {
  //   unsigned long elapsed = millis() - gameOverStartTime;
  //   if (elapsed < 5000) {
  //     static unsigned long lastFlash = 0;
  //     static bool showScore = false;
  //     if (millis() - lastFlash > 500) {
  //       lastFlash = millis();
  //       showScore = !showScore;
  //       display.displayClear();
  //       if (showScore) {
  //         display.displayText(String(score).c_str(), PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  //       } else {
  //         display.displayText("Game Over", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  //       }
  //       display.displayAnimate();
  //     }
  //   } else {
  //     gameOver = false;
  //     display.displayScroll("Press button to start", PA_LEFT, PA_SCROLL_LEFT, 100);
  //   }
  // }
}
