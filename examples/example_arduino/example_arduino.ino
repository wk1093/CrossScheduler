#include <Arduino.h>
#include "CrossScheduler.h"

void constantRunning(ScheduleContext self) {
  while (self.poll()) {
    Serial.println("poll");
    self.sleep(100);
  }
}

void myFastLoop() {
  Serial.print("FastLoop");
}

void mySlowLoop() {
  Serial.println("SlowLoop");
  
  Schedule.afterMS(1000, mySlowLoop);
}

void mySlowFunction(ScheduleContext self) {
  Serial.println("StartSlowFunc");
  self.sleep(2000);
  Serial.println("EndSlowFunc");
}

void buttonPress() {
  Serial.println("BUTTON PRESSED");
}

void schedule() {
  Serial.begin(115200);
  pinMode(3, INPUT_PULLUP);
  Schedule.listenPress([]() { return digitalRead(3) == LOW; }, buttonPress, 10);
  Schedule.sleep(500); // Let the serial get setup before starting tasks.
  Schedule.loop(250, myFastLoop);
  Schedule.doTask(mySlowLoop);
  Schedule.doTask(mySlowFunction);
  static ScheduleContext handle = Schedule.afterMS(3000, constantRunning);
  Schedule.afterMS(3500, [](ScheduleContext self) {
    Serial.println("Cancelling constantRunning");
    self.data<ScheduleContext>()->cancel();
  }, &handle);
}
