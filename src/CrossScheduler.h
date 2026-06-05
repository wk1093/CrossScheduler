#pragma once

#include <stddef.h>
#include <stdint.h>

#ifndef SCHEDULER_HANDLE_SUBTYPE
#if defined(ARDUINO)
#define SCHEDULER_HANDLE_SUBTYPE uint8_t
#else
#define SCHEDULER_HANDLE_SUBTYPE uint16_t
#endif
#endif

#ifndef SCHEDULER_HANDLE_IDTYPE
#if defined(ARDUINO)
#define SCHEDULER_HANDLE_IDTYPE uint16_t
#else
#define SCHEDULER_HANDLE_IDTYPE uint32_t
#endif
#endif

typedef SCHEDULER_HANDLE_SUBTYPE HandlePart_t;
typedef SCHEDULER_HANDLE_IDTYPE HandleId_t;

#ifndef SCHEDULER_TIME
#ifdef ARDUINO
#define SCHEDULER_TIME() millis()
#else
#include <chrono>
#define SCHEDULER_TIME() std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()
#endif
#endif

#ifdef ARDUINO
#include <Arduino.h>
#endif

#ifndef SCHEDULER_CUSTOM_HANDLE
#if defined(ARDUINO)
struct ScheduleHandle {
  HandleId_t id = 0;
  bool listener = false;

  bool isValid() const { return id != 0; }
  void invalidate() { id = 0; }
  HandlePart_t getIndex() const { return id & 0xFF; }
  HandlePart_t getToken() const { return (id >> 8) & 0xFF; }

  ScheduleHandle() {}
  ScheduleHandle(HandlePart_t token, HandlePart_t index, bool isListener = false) : listener(isListener) {
    id = ((uint16_t)token << 8) | index;
  }
};
#else
struct ScheduleHandle {
  HandleId_t id = 0;
  bool listener = false;

  bool isValid() const { return id != 0; }
  void invalidate() { id = 0; }
  HandlePart_t getIndex() const { return id & 0xFFFF; }
  HandlePart_t getToken() const { return (id >> 16) & 0xFFFF; }

  ScheduleHandle() {}
  ScheduleHandle(HandlePart_t token, HandlePart_t index, bool isListener = false) : listener(isListener) {
    id = ((uint32_t)token << 16) | index;
  }
};
#endif
#endif

class Schedule_t;
extern const Schedule_t Schedule;

struct ScheduleContext {
  ScheduleHandle handle;
  void* userData;

  inline void sleep(unsigned long ms) const;
  inline bool poll() const;
  inline void cancel();

  template<typename T>
  T* data() const {
    return static_cast<T*>(userData);
  }

  ScheduleContext() : handle(), userData(nullptr) {}
  ScheduleContext(ScheduleHandle h) : handle(h), userData(nullptr) {}
  ScheduleContext(ScheduleHandle h, void* data) : handle(h), userData(data) {}
};

class Schedule_t {
public:
  typedef void (*ContextCallback)(ScheduleContext);
  typedef void (*FlatCallback)();
  typedef union {
    ContextCallback ctx;
    FlatCallback flat;
  } Callback;
  typedef bool (*ConditionFn)();
  typedef void (*LogCallback)(const char*);

  struct Task {
    Callback callback = {0};
    bool hasContext = false;
    void* userData = nullptr;
    unsigned long runAt = 0;
    unsigned long interval = 0;
    HandlePart_t token = 0;
    bool active = false;
    bool running = false;
    bool isLoop = false;
  };

  enum WatchMode {
    ALWAYS,
    PRESS,
    ONCE
  };

  struct WatchedTask {
    ConditionFn condition = nullptr;
    Callback callback = {0};
    bool hasContext = false;
    void* userData = nullptr;
    unsigned long interval = 0;
    unsigned long lastChecked = 0;
    HandlePart_t token = 0;
    bool active = false;
    WatchMode mode = WatchMode::ALWAYS;
    bool waiting = false;
  };

#ifndef SCHEDULER_TASK_MAX
#if defined(ARDUINO)
  static const int MAX_TASKS = 10;
#else
  static const int MAX_TASKS = 100;
#endif
#else
  static const int MAX_TASKS = SCHEDULER_TASK_MAX;
#endif

#ifndef SCHEDULER_LISTENER_MAX
#if defined(ARDUINO)
  static const int MAX_LISTENERS = 5;
#else
  static const int MAX_LISTENERS = 50;
#endif
#else
  static const int MAX_LISTENERS = SCHEDULER_LISTENER_MAX;
#endif

  static Task taskPool[MAX_TASKS];
  static WatchedTask watchPool[MAX_LISTENERS];
  static LogCallback logCallback;

  ScheduleContext scheduleAt(unsigned long time, Callback cb, bool hasContext, void* data = nullptr) const;

  inline ScheduleContext scheduleAt(unsigned long time, FlatCallback cb, void* data = nullptr) const {
    return scheduleAt(time, makeFlat(cb), false, data);
  }

  inline ScheduleContext scheduleAt(unsigned long time, ContextCallback cb, void* data = nullptr) const {
    return scheduleAt(time, makeCtx(cb), true, data);
  }

  inline ScheduleContext doTask(Callback cb, bool hasContext, void* data = nullptr) const {
    return scheduleAt(SCHEDULER_TIME(), cb, hasContext, data);
  }

  inline ScheduleContext doTask(FlatCallback cb, void* data = nullptr) const {
    return doTask(makeFlat(cb), false, data);
  }

  inline ScheduleContext doTask(ContextCallback cb, void* data = nullptr) const {
    return doTask(makeCtx(cb), true, data);
  }

  inline ScheduleContext afterMS(unsigned long ms, Callback cb, bool hasContext, void* data = nullptr) const {
    return scheduleAt(SCHEDULER_TIME() + ms, cb, hasContext, data);
  }

  inline ScheduleContext afterMS(unsigned long ms, FlatCallback cb, void* data = nullptr) const {
    return afterMS(ms, makeFlat(cb), false, data);
  }

  inline ScheduleContext afterMS(unsigned long ms, ContextCallback cb, void* data = nullptr) const {
    return afterMS(ms, makeCtx(cb), true, data);
  }

  ScheduleContext listen(ConditionFn cond, Callback cb, unsigned long interval = 0, WatchMode mode = WatchMode::ALWAYS,
                         bool hasContext = false, void* data = nullptr) const;

  inline ScheduleContext listen(ConditionFn cond, FlatCallback cb, unsigned long interval = 0,
                                WatchMode mode = WatchMode::ALWAYS, void* data = nullptr) const {
    return listen(cond, makeFlat(cb), interval, mode, false, data);
  }

  inline ScheduleContext listen(ConditionFn cond, ContextCallback cb, unsigned long interval = 0,
                                WatchMode mode = WatchMode::ALWAYS, void* data = nullptr) const {
    return listen(cond, makeCtx(cb), interval, mode, true, data);
  }

  inline ScheduleContext listenOnce(ConditionFn cond, Callback cb, unsigned long interval = 0,
                                    bool hasContext = false, void* data = nullptr) const {
    return listen(cond, cb, interval, WatchMode::ONCE, hasContext, data);
  }

  inline ScheduleContext listenOnce(ConditionFn cond, FlatCallback cb, unsigned long interval = 0,
                                    void* data = nullptr) const {
    return listenOnce(cond, makeFlat(cb), interval, false, data);
  }

  inline ScheduleContext listenOnce(ConditionFn cond, ContextCallback cb, unsigned long interval = 0,
                                    void* data = nullptr) const {
    return listenOnce(cond, makeCtx(cb), interval, true, data);
  }

  inline ScheduleContext listenPress(ConditionFn cond, Callback cb, unsigned long interval = 0,
                                     bool hasContext = false, void* data = nullptr) const {
    return listen(cond, cb, interval, WatchMode::PRESS, hasContext, data);
  }

  inline ScheduleContext listenPress(ConditionFn cond, FlatCallback cb, unsigned long interval = 0,
                                     void* data = nullptr) const {
    return listenPress(cond, makeFlat(cb), interval, false, data);
  }

  inline ScheduleContext listenPress(ConditionFn cond, ContextCallback cb, unsigned long interval = 0,
                                     void* data = nullptr) const {
    return listenPress(cond, makeCtx(cb), interval, true, data);
  }

  void update() const;

  inline void begin(void (*initFn)()) const {
    if (initFn) {
      initFn();
    }
  }

  void sleep(unsigned long ms) const;

  inline void sleep(ScheduleContext ctx, unsigned long ms) const {
    sleep(ctx.handle, ms);
  }

  void sleep(ScheduleHandle handle, unsigned long ms) const;

  bool poll() const;

  inline bool poll(ScheduleContext ctx) const {
    return poll(ctx.handle);
  }

  bool poll(ScheduleHandle handle) const;

  ScheduleContext loop(unsigned long ms, Callback cb, bool hasContext = false, void* userData = nullptr) const;

  inline ScheduleContext loop(unsigned long ms, FlatCallback cb, void* userData = nullptr) const {
    return loop(ms, makeFlat(cb), false, userData);
  }

  inline ScheduleContext loop(unsigned long ms, ContextCallback cb, void* userData = nullptr) const {
    return loop(ms, makeCtx(cb), true, userData);
  }

  inline void cancel(ScheduleContext ctx) const {
    cancel(ctx.handle);
  }

  void cancel(ScheduleHandle& handle) const;
  void abortTasks() const;
  void abortListeners() const;

  inline void abortAll() const {
    abortTasks();
    abortListeners();
  }

private:
  static inline Callback makeFlat(FlatCallback cb) {
    Callback callback = {0};
    callback.flat = cb;
    return callback;
  }

  static inline Callback makeCtx(ContextCallback cb) {
    Callback callback = {0};
    callback.ctx = cb;
    return callback;
  }
};

inline void ScheduleContext::sleep(unsigned long ms) const {
  Schedule.sleep(handle, ms);
}

inline bool ScheduleContext::poll() const {
  return Schedule.poll(handle);
}

inline void ScheduleContext::cancel() {
  Schedule.cancel(handle);
}
