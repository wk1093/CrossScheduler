#include "CrossScheduler.h"

#include <cstdlib>
#include <iostream>

static bool flag = false;
static int toggles = 0;

bool flagIsSet() {
  return flag;
}

bool enoughToggles() {
  return toggles >= 8;
}

void toggleFlag() {
  flag = !flag;
  toggles++;
  std::cout << "toggle " << toggles << ": " << (flag ? "true" : "false") << std::endl;
}

void onAlways() {
  std::cout << "ALWAYS: flag true" << std::endl;
}

void onPress() {
  std::cout << "PRESS: rising edge" << std::endl;
}

void stopProgram() {
  std::cout << "Stopping demo" << std::endl;
  std::exit(0);
}

void schedule() {
  std::cout << "Desktop watch mode demo" << std::endl;

  Schedule.loop(200, toggleFlag);
  Schedule.listen(flagIsSet, onAlways, 100);
  Schedule.listenPress(flagIsSet, onPress, 50);
  Schedule.listenOnce(enoughToggles, stopProgram, 50);
}
