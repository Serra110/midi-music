
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <MIDI.h>


Adafruit_USBD_MIDI usb_midi;

MIDI_CREATE_INSTANCE(
  Adafruit_USBD_MIDI,
  usb_midi,
  MIDI
);
//pin config

// Keys
const byte keyPins[] = {
  0, 1, 2, 3, 6, 21, 22
};

const byte keyNotes[] = {
  60, 62, 64, 65, 67, 69, 71
};

const byte KEY_COUNT = 7;

// Potentiometers
const byte potPins[] = {26, 27};
const byte potCC[] = {1, 7};
const byte POT_COUNT = 2;

// Rotary Encoder
const byte encoderA = 10;
const byte encoderB = 11;

// Switches
const byte switchPins[] = {7, 4, 5};
const byte switchCC[] = {20, 21, 22};
const byte SWITCH_COUNT = 3;

// lights
const byte ledPin = 8;

// midi
const byte midiChannel = 1;
const byte velocity = 100;



const unsigned long debounceTime = 5;

struct Button {
  bool stableState;
  bool lastReading;
  unsigned long lastChange;
};

Button keys[KEY_COUNT];
Button switches[SWITCH_COUNT];

bool updateButton(Button &button, byte pin) {

  bool reading = digitalRead(pin);

  if (reading != button.lastReading) {
    button.lastReading = reading;
    button.lastChange = millis();
  }

  if (millis() - button.lastChange >= debounceTime) {

    if (reading != button.stableState) {
      button.stableState = reading;
      return true;
    }
  }

  return false;
}

//potentiometers

int previousPotValues[POT_COUNT] = {-1, -1};

void updatePots() {

  for (int i = 0; i < POT_COUNT; i++) {

    int rawValue = analogRead(potPins[i]);

    byte midiValue = map(rawValue, 0, 4095, 0, 127);

    if (midiValue != previousPotValues[i]) {

      MIDI.sendControlChange(
        potCC[i],
        midiValue,
        midiChannel
      );

      previousPotValues[i] = midiValue;
    }
  }
}

//rotatory encoder

byte previousEncoderState = 0;

int encoderPosition = 64;
int encoderTicks = 0;

const int8_t encoderTable[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

void updateEncoder() {

  byte currentState =
    (digitalRead(encoderA) << 1) |
     digitalRead(encoderB);

  byte index = (previousEncoderState << 2) |
                currentState;

  encoderTicks += encoderTable[index];

  previousEncoderState = currentState;

  if (encoderTicks >= 4) {

    encoderTicks = 0;

    encoderPosition = min(127, encoderPosition + 1);

    MIDI.sendControlChange(
      16, encoderPosition, midiChannel
    );
  }

  if (encoderTicks <= -4) {

    encoderTicks = 0;

    encoderPosition = max(0, encoderPosition - 1);

    MIDI.sendControlChange(
      16, encoderPosition, midiChannel
    );
  }
}


void setup() {

  analogReadResolution(12);

  // Keys
  for (int i = 0; i < KEY_COUNT; i++) {

    pinMode(keyPins[i], INPUT_PULLUP);

    keys[i].stableState = digitalRead(keyPins[i]);
    keys[i].lastReading = keys[i].stableState;
    keys[i].lastChange = millis();
  }

  // Switches
  for (int i = 0; i < SWITCH_COUNT; i++) {

    pinMode(switchPins[i], INPUT_PULLUP);

    switches[i].stableState = digitalRead(switchPins[i]);
    switches[i].lastReading = switches[i].stableState;
    switches[i].lastChange = millis();
  }

  // Encoder
  pinMode(encoderA, INPUT_PULLUP);
  pinMode(encoderB, INPUT_PULLUP);

  previousEncoderState =
    (digitalRead(encoderA) << 1) |
     digitalRead(encoderB);

  // LEDs
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  // MIDI initialization
  MIDI.begin(MIDI_CHANNEL_OMNI);
  MIDI.turnThruOff();

  // Wait for USB connection
  while (!TinyUSBDevice.mounted()) {
    delay(1);
  }
}


void loop() {

  bool anyKeyPressed = false;


  // keys

  for (int i = 0; i < KEY_COUNT; i++) {

    if (updateButton(keys[i], keyPins[i])) {

      if (keys[i].stableState == LOW) {

        MIDI.sendNoteOn(
          keyNotes[i],
          velocity,
          midiChannel
        );

      } else {

        MIDI.sendNoteOff(
          keyNotes[i],
          0,
          midiChannel
        );
      }
    }

    if (keys[i].stableState == LOW) {
      anyKeyPressed = true;
    }
  }

  // potentiometers
  updatePots();
  // encoder
  updateEncoder();

  // switces
  for (int i = 0; i < SWITCH_COUNT; i++) {

    if (updateButton(switches[i], switchPins[i])) {

      byte value =
        switches[i].stableState == LOW ? 127 : 0;

      MIDI.sendControlChange(
        switchCC[i],
        value,
        midiChannel
      );
    }
  }

//lights
  digitalWrite(
    ledPin,
    anyKeyPressed ? HIGH : LOW
  );
}
