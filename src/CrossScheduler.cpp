#include "CrossScheduler.h"

#if !defined(ARDUINO)
#include <iostream>
#endif

namespace {
#ifdef ARDUINO
void defaultLog(const char* msg) {
  Serial.println(msg);
}
#else
void defaultLog(const char* msg) {
  std::cerr << msg << std::endl;
}
#endif
}

Schedule_t::Task Schedule_t::taskPool[Schedule_t::MAX_TASKS];
Schedule_t::WatchedTask Schedule_t::watchPool[Schedule_t::MAX_LISTENERS];
Schedule_t::LogCallback Schedule_t::logCallback = defaultLog;

const Schedule_t Schedule;

ScheduleContext Schedule_t::scheduleAt(unsigned long time, Callback cb, bool hasContext, void* data) const {
  for (int i = 0; i < MAX_TASKS; i++) {
    if (!taskPool[i].active) {
      taskPool[i].callback = cb;
      taskPool[i].hasContext = hasContext;
      taskPool[i].runAt = time;
      taskPool[i].active = true;
      taskPool[i].isLoop = false;
      taskPool[i].token++;
      if (taskPool[i].token == 0) {
        taskPool[i].token = 1;
      }
      taskPool[i].userData = data;
      return ScheduleContext{ScheduleHandle(taskPool[i].token, i), data};
    }
  }

  if (logCallback) {
    logCallback("Error: Schedule task pool full!");
  }
  return ScheduleContext{};
}

ScheduleContext Schedule_t::listen(ConditionFn cond, Callback cb, unsigned long interval,
                                   WatchMode mode, bool hasContext, void* data) const {
  for (int i = 0; i < MAX_LISTENERS; i++) {
    if (!watchPool[i].active) {
      watchPool[i].condition = cond;
      watchPool[i].callback = cb;
      watchPool[i].hasContext = hasContext;
      watchPool[i].interval = interval;
      watchPool[i].lastChecked = 0;
      watchPool[i].active = true;
      watchPool[i].mode = mode;
      watchPool[i].waiting = false;
      watchPool[i].userData = data;
      watchPool[i].token++;
      if (watchPool[i].token == 0) {
        watchPool[i].token = 1;
      }
      return ScheduleContext{ScheduleHandle(watchPool[i].token, i, true), data};
    }
  }

  if (logCallback) {
    logCallback("Error: Schedule listener pool full!");
  }
  return ScheduleContext{};
}

void Schedule_t::update() const {
  unsigned long currentMillis = SCHEDULER_TIME();

  for (int i = 0; i < MAX_LISTENERS; i++) {
    if (!watchPool[i].active) {
      continue;
    }

    if (currentMillis - watchPool[i].lastChecked >= watchPool[i].interval) {
      watchPool[i].lastChecked = currentMillis;

      if (watchPool[i].condition) {
        bool isTrue = watchPool[i].condition();

        switch (watchPool[i].mode) {
          case WatchMode::ALWAYS:
            if (isTrue) {
              doTask(watchPool[i].callback, watchPool[i].hasContext, watchPool[i].userData);
            }
            break;

          case WatchMode::PRESS:
            if (isTrue) {
              if (!watchPool[i].waiting) {
                doTask(watchPool[i].callback, watchPool[i].hasContext, watchPool[i].userData);
                watchPool[i].waiting = true;
              }
            } else {
              watchPool[i].waiting = false;
            }
            break;

          case WatchMode::ONCE:
            if (isTrue) {
              doTask(watchPool[i].callback, watchPool[i].hasContext, watchPool[i].userData);
              watchPool[i].active = false;
            }
            break;
        }
      }
    }
  }

  for (int i = 0; i < MAX_TASKS; i++) {
    if (taskPool[i].active && !taskPool[i].running && (long)(currentMillis - taskPool[i].runAt) >= 0) {
      taskPool[i].running = true;
      Callback cb = taskPool[i].callback;
      ScheduleContext context{ScheduleHandle(taskPool[i].token, i, false), taskPool[i].userData};

      if (taskPool[i].hasContext) {
        if (cb.ctx) {
          cb.ctx(context);
        }
      } else {
        if (cb.flat) {
          cb.flat();
        }
      }

      taskPool[i].running = false;

      if (taskPool[i].isLoop) {
        taskPool[i].runAt += taskPool[i].interval;
        if ((long)(currentMillis - taskPool[i].runAt) >= 0) {
          unsigned long intervalsMissed = (currentMillis - taskPool[i].runAt) / taskPool[i].interval + 1;
          taskPool[i].runAt += intervalsMissed * taskPool[i].interval;
        }
      } else {
        taskPool[i].active = false;
      }
    }
  }
}

void Schedule_t::sleep(unsigned long ms) const {
  unsigned long startTime = SCHEDULER_TIME();

  while (SCHEDULER_TIME() - startTime < ms) {
    update();
  }
}

void Schedule_t::sleep(ScheduleHandle handle, unsigned long ms) const {
  unsigned long startTime = SCHEDULER_TIME();

  while (SCHEDULER_TIME() - startTime < ms) {
    if (!poll(handle)) {
      break;
    }
    update();
  }
}

bool Schedule_t::poll() const {
  update();
  return true;
}

bool Schedule_t::poll(ScheduleHandle handle) const {
  update();
  if (!handle.isValid()) {
    return false;
  }

  if (handle.listener) {
    if (handle.getIndex() < MAX_LISTENERS && watchPool[handle.getIndex()].active &&
        watchPool[handle.getIndex()].token == handle.getToken()) {
      return true;
    }
  } else {
    if (handle.getIndex() < MAX_TASKS && taskPool[handle.getIndex()].active &&
        taskPool[handle.getIndex()].token == handle.getToken()) {
      return true;
    }
  }

  return false;
}

ScheduleContext Schedule_t::loop(unsigned long ms, Callback cb, bool hasContext, void* userData) const {
  for (int i = 0; i < MAX_TASKS; i++) {
    if (!taskPool[i].active) {
      taskPool[i].callback = cb;
      taskPool[i].hasContext = hasContext;
      taskPool[i].userData = userData;
      taskPool[i].runAt = SCHEDULER_TIME() + ms;
      taskPool[i].interval = ms;
      taskPool[i].active = true;
      taskPool[i].isLoop = true;
      taskPool[i].token++;
      if (taskPool[i].token == 0) {
        taskPool[i].token = 1;
      }

      return ScheduleContext{ScheduleHandle(taskPool[i].token, i, false), taskPool[i].userData};
    }
  }

  if (logCallback) {
    logCallback("Error: Schedule task pool full!");
  }
  return ScheduleContext{};
}

void Schedule_t::cancel(ScheduleHandle& handle) const {
  if (!handle.isValid()) {
    return;
  }

  if (handle.listener) {
    if (handle.getIndex() < MAX_LISTENERS && watchPool[handle.getIndex()].active &&
        watchPool[handle.getIndex()].token == handle.getToken()) {
      watchPool[handle.getIndex()].active = false;
      handle.invalidate();
    }
  } else {
    if (handle.getIndex() < MAX_TASKS && taskPool[handle.getIndex()].active &&
        taskPool[handle.getIndex()].token == handle.getToken()) {
      taskPool[handle.getIndex()].active = false;
      handle.invalidate();
    }
  }
}

void Schedule_t::abortTasks() const {
  for (int i = 0; i < MAX_TASKS; i++) {
    taskPool[i].active = false;
    taskPool[i].running = false;
  }
}

void Schedule_t::abortListeners() const {
  for (int i = 0; i < MAX_LISTENERS; i++) {
    watchPool[i].active = false;
  }
}

#if defined(ARDUINO) && !defined(SCHEDULER_CUSTOM_SETUP)
void schedule();

void setup() {
  Schedule.begin(schedule);
}

void loop() {
  Schedule.update();
}
#endif

#if !defined(ARDUINO) && !defined(SCHEDULER_CUSTOM_MAIN)
void schedule();

int main() {
  Schedule.begin(schedule);
  while (true) {
    Schedule.update();
  }
  return 0;
}
#endif
