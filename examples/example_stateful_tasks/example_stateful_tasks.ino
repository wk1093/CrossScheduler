#include <Arduino.h>
#include "CrossScheduler.h"

struct CounterState {
  int value;
  int maxValue;
};

void printCounter(ScheduleContext self) {
  CounterState* state = self.data<CounterState>();
  if (!state) {
    return;
  }

  state->value++;
  Serial.print("counter=");
  Serial.println(state->value);

  if (state->value >= state->maxValue) {
    Serial.println("counter complete");
    self.cancel();
  }
}

void afterDone() {
  Serial.println("running delayed follow-up task");
}

void schedule() {
  Serial.begin(115200);
  static CounterState state = {0, 10};

  Schedule.loop(250, printCounter, &state);
  Schedule.afterMS(3500, afterDone);
}
