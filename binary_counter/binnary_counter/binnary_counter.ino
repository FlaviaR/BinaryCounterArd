#include <ezButton.h>

const int buttonPinIncr = 5;
const int buttonPinDecr = 2;  // the number of the pushbutton pins

ezButton incButton(5);
ezButton decButton(2);

// To increase / decrease number of LEDs:
    // Update the variables below
    // Update the variables in the ledArray
    // Update storedLedStateBeforeClear
    // Update the pinmodes in the SETUP function

const int ledBit0 = 12;     
const int ledBit1 = 11;      
const int ledBit2 = 10;  
const int ledBit3 = 9;     
const int ledBit4 = 8;      
const int ledBit5 = 7;      
const int ledBit6 = 6;      


int ledArray[] = {ledBit6, ledBit5, ledBit4, ledBit3, ledBit2, ledBit1, ledBit0}; //add more leds here

int storedLedStateBeforeClear[] = {0, 0, 0, 0, 0, 0, 0}; //currently stored LED states (0 is low, 1 is high)

int ledArrayLength = sizeof(ledArray)/sizeof(ledArray[0]);

int digitalPin = 4;   // KY-037 digital interface
int analogPin = A0;   // KY-037 analog interface
int ledPin = 13;      // Arduino LED pin
int digitalVal;       // digital readings
int analogVal;        // analog readings


int maxNumRepresented = 0; // maximum possible number to represent with the current available LEDs

unsigned long previousTime = 0;
int interval = 20000; // 20 seconds



// variables will change:
int buttonIncrState = 0, buttonDecrState = 0;  // variable for reading the pushbuttons status
int countValue = 0; // current count
int prestate = 0;

void setup() {
    // initialize the LED pin as an output
    //LED flashes during both increment and decrement of counter

    pinMode(ledBit0, OUTPUT);
    pinMode(ledBit1, OUTPUT);
    pinMode(ledBit2, OUTPUT);
    pinMode(ledBit3, OUTPUT);
    pinMode(ledBit4, OUTPUT);
    pinMode(ledBit5, OUTPUT);
    pinMode(ledBit6, OUTPUT);

    pinMode(digitalPin,INPUT); 
    pinMode(analogPin, INPUT);
    pinMode(ledPin,OUTPUT);    


    // initialize the pushbutton pin as an input:
    pinMode(buttonPinIncr, INPUT);
    pinMode(buttonPinDecr, INPUT);
    Serial.begin(9600);
    delay(500);

    maxNumRepresented =  calculateMaxNumRepresentedbByLeds();
}



// Get right most bit
bool getBitAt0(int num) {
    return ((num & 1) != 0);
}

int calculateMaxNumRepresentedbByLeds() {
    double num = 1.0;
    for (int i = 0; i < ledArrayLength; i++) {
        num += (pow(2, i));
    }
    return (int)num; // casting double to int returns a reduced value. 31.0 is returned as 30.0 - is this due to number of bits? weird
}

// -------------------------------------------------------


// LED ---------------------- //
void clearAllLeds() {
    for (int i = 0; i < ledArrayLength; i++) {
        digitalWrite(ledArray[i], LOW);
    }
}

void turnOnAllLeds() {
    for (int i = 0; i < ledArrayLength; i++) {
        digitalWrite(ledArray[i], HIGH);
    }
}

void storeLedStates() {
    for (int i = 0; i < ledArrayLength; i++) {
        //         Serial.println((","));

        // Serial.println(digitalRead(ledArray[i]));
        //         Serial.println((","));

        storedLedStateBeforeClear[i] = digitalRead(ledArray[i]);
    }
}

// Reads and physically alters the LEDs to be turned on or off
void readStoredLedState() {
    for (int i = 0; i < ledArrayLength; i++) {
        // Serial.println(storedLedStateBeforeClear[i]);

        if (storedLedStateBeforeClear[i] == 0) digitalWrite(ledArray[i], LOW);
        else if (storedLedStateBeforeClear[i] == 1) digitalWrite(ledArray[i], HIGH);
    }
}

void turnOnLed(int index, bool shouldTurnOn) {
    if (index < 0 || index > (ledArrayLength - 1)) {
        return;
    }
    if (shouldTurnOn) {
        digitalWrite(ledArray[index], HIGH);
    } else {
        digitalWrite(ledArray[index], LOW);
    }
}
// -------------------------------------------------------


// Counter ---------------------- //

// Update the physical  state of the LEDs
void updateLedCounter() {
    int curLedToUpdate = ledArrayLength - 1; // which led is currently being checked
    int shiftedCounter = countValue;

    int bit0 = getBitAt0(shiftedCounter); // shiftedCounter currently matches countValue

    turnOnLed(curLedToUpdate, bit0 > 0);

    while (shiftedCounter > 0){
        curLedToUpdate--;
        shiftedCounter = shiftedCounter >> 1;

        int bit = getBitAt0(shiftedCounter);
        turnOnLed(curLedToUpdate, bit > 0);
    }

}


int allBtnStates;
unsigned long btnTimeStamp = 0;

void displayCounterAndCheckForUpdates() {
    
// read the state of the pushbutton
    buttonIncrState = digitalRead(buttonPinIncr);
    buttonDecrState = digitalRead(buttonPinDecr);
    int allButtonStates = buttonIncrState +  2*buttonDecrState;


    if(allButtonStates < 4){ //Any button pressed
        if(btnTimeStamp == 0) btnTimeStamp = millis(); // debounce 150ms
        else if(millis() - btnTimeStamp > 150){

            switch(allButtonStates){
                case 3: handleBothButtonsPressed(); break;
                case 2: handleButtonDecrement(); break;
                case 1: handleButtonIncrement(); break;
                case 0: prestate = 0; break; 
            }
            btnTimeStamp = 0; //Reset timestamp
        }
    }
}

void handleButtonIncrement() {
    if (prestate == 0 && countValue < maxNumRepresented) {
        countValue++;
        updateLedCounter();

        prestate = 1;
    }
}

void handleButtonDecrement() {
    if (prestate == 0 && countValue > 0) {
        countValue--;
        updateLedCounter();

        prestate = 1;
    }
}

void handleBothButtonsPressed() {
    animateLEDsBeforeClear();
    clearAllLeds();

    countValue = 0;

    prestate = 1;

}

// -------------------------------------------------------

bool shouldAllowChanges = false;
bool nonBlockingMillisOngoing = false;


// Microphone ------------------------
void nonBlockingMillis() {
    unsigned long currentTime = millis();

    // runs every 'interval' secs
    if ((currentTime - previousTime >= interval) && nonBlockingMillisOngoing) {

        shouldAllowChanges = false;
        nonBlockingMillisOngoing = false;    
        storeLedStates();
        
        // turn LED off
        digitalWrite(ledPin, LOW);

        delay(100);
        clearAllLeds();
    } else {
        if (nonBlockingMillisOngoing) {
            shouldAllowChanges = true;
        }
    }
}

void checkMicrophone() {

  int mn = 1024;
  int mx = 0;

  for (int i = 0; i < 100; ++i) {
    int val = analogRead(analogPin);
    mn = min(mn, val);
    mx = max(mx, val);
  }

  int delta = mx - mn;

  if (delta > 30 && !shouldAllowChanges) {

    if (!nonBlockingMillisOngoing){
        nonBlockingMillisOngoing = true;
        previousTime = millis();
    } 


    // turn LED on
    digitalWrite(ledPin, HIGH);
 
    shouldAllowChanges = true;

    animateLEDsBase();

    readStoredLedState();
  }

}

#define FADE_PEDIOD 3000  // fade time is 3 seconds
unsigned long fadeStartTime;

// To play before current LED counter is displayed
void animateLEDsBase() {
    for (int i = ledArrayLength - 1; i >= 0; i--) {
        digitalWrite(ledArray[i], HIGH);
        delay(50);
        digitalWrite(ledArray[i], LOW);
    } 

    for (int i = 0; i < ledArrayLength; i++) {
        digitalWrite(ledArray[i], HIGH);
        delay(50);
        digitalWrite(ledArray[i], LOW);
    }
}

void animateLEDsBeforeClear() {
    for (int i = 0; i < 3; i++) {
        turnOnAllLeds();
        delay(200);
        clearAllLeds();
        delay(200);

    } 
}

void loop() {
    nonBlockingMillis();
    checkMicrophone();
    if (shouldAllowChanges) {
         displayCounterAndCheckForUpdates();
    } 


}