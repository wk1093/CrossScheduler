#include <Arduino.h>
#include "CrossScheduler.h"

static bool signalState = false;
static unsigned long startMs = 0;

bool signalIsHigh() {
  return signalState;
}

bool hasBeenFiveSeconds() {
  return millis() - startMs >= 5000;
}

void toggleSignal() {
  signalState = !signalState;
  Serial.print("signal=");
  Serial.println(signalState ? "HIGH" : "LOW");
}

void onAlways() {
  Serial.println("ALWAYS fired while signal is HIGH");
}

void onPress() {
  Serial.println("PRESS fired on rising edge");
}

void onOnce() {
  Serial.println("ONCE fired at +5s and removed itself");
}

void schedule() {
  Serial.begin(115200);
  startMs = millis();

  Schedule.loop(700, toggleSignal);
  Schedule.listen(signalIsHigh, onAlways, 200);
  Schedule.listenPress(signalIsHigh, onPress, 50);
  Schedule.listenOnce(hasBeenFiveSeconds, onOnce, 100);
}
