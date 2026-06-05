#include "CrossScheduler.h"

#include <iostream>

void constantRunning(ScheduleContext self) {
  while (self.poll()) {
    std::cout << "poll" << std::endl;
    self.sleep(100);
  }
}

void myFastLoop() {
  std::cout << "FastLoop" << std::endl;
}

void mySlowLoop() {
  std::cout << "SlowLoop" << std::endl;
  
  Schedule.afterMS(1000, mySlowLoop);
}

void mySlowFunction(ScheduleContext self) {
  std::cout << "StartSlowFunc" << std::endl;
  self.sleep(2000);
  std::cout << "EndSlowFunc" << std::endl;
}

void buttonPress() {
  std::cout << "BUTTON PRESSED" << std::endl;
}

void schedule() {
  std::cout << "Starting schedule" << std::endl;
  Schedule.sleep(500); // Let the serial get setup before starting tasks.
  Schedule.loop(250, myFastLoop);
  Schedule.doTask(mySlowLoop);
  Schedule.doTask(mySlowFunction);
  static ScheduleContext handle = Schedule.afterMS(3000, constantRunning);
  Schedule.afterMS(3500, [](ScheduleContext self) {
    std::cout << "Cancelling constant" << std::endl;
    self.data<ScheduleContext>()->cancel();
  }, &handle);
}