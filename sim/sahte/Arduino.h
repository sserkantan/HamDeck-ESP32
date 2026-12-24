#ifndef RTC_NOINIT_ATTR
#define RTC_NOINIT_ATTR
#endif
// Host stand-ins for the Arduino / ESP32 environment, so the whole sketch can run on a PC with a virtual clock.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cstdarg>
#include <cmath>
#include <ctime>
#include <cctype>
#include <string>
#include <vector>
#include <map>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <algorithm>
#include <unistd.h>
#include <strings.h>
using String = std::string;
#define PROGMEM
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define DEG_TO_RAD 0.017453292519943295f
#define RAD_TO_DEG 57.29577951308232f
template <class T, class U, class V> static inline T constrain(T v, U lo, V hi) { return v < (T)lo ? (T)lo : v > (T)hi ? (T)hi : v; }
using std::min; using std::max; using std::isnan;
namespace sim { extern std::vector<uint32_t> ledLog; }
void rgbLedWrite(uint8_t pin, uint8_t r, uint8_t g, uint8_t b);
namespace sim { extern uint64_t us; extern std::map<std::string, std::string> nvs; extern int bootBtn; extern long timeBase; extern std::vector<std::string> serialLog; }
uint32_t millis(); uint32_t micros(); void delay(uint32_t ms); void delayMicroseconds(uint32_t us);
void pinMode(int, int); int digitalRead(int); void digitalWrite(int, int);
void configTzTime(const char* tz, const char* a, const char* b = nullptr, const char* c = nullptr);
long sim_time(void*);
#include <sys/time.h>
int sim_settimeofday(const struct timeval* tv);
inline bool psramFound() { return true; }
void* ps_malloc(size_t n); void* heap_caps_malloc(size_t n, int); void* heap_caps_realloc(void* p, size_t n, int); void heap_caps_free(void* p);
#define MALLOC_CAP_SPIRAM 1
class Print { public: virtual ~Print() {} virtual size_t write(uint8_t) = 0; virtual size_t write(const uint8_t* b, size_t n) { size_t k = 0; while (k < n && write(b[k])) k++; return k; } virtual void flush() {} };
class Stream : public Print { public: virtual int available() = 0; virtual int read() = 0; virtual int peek() = 0; };
#define SERIAL_8N1 0x800001c
#define HAMDECK_NO_RX_TASK 1   // simulatorde baglanti okuma gorevi yok: okuma hkService icinden
typedef enum { UART_NO_ERROR, UART_BREAK_ERROR, UART_BUFFER_FULL_ERROR, UART_FIFO_OVF_ERROR, UART_FRAME_ERROR, UART_PARITY_ERROR } hardwareSerial_error_t;
struct HardwareSerial { void onReceiveError(void (*)(hardwareSerial_error_t)) {} int rxFifoFull = 0, rxFifoFullAtBegin = -1; bool setRxFIFOFull(uint8_t n) { rxFifoFull = n; return true; } std::string* in = nullptr; std::string* out = nullptr; long baud = 0; int rxPin = -99, txPin = -99; bool open = false; void begin(long b, uint32_t, int rx, int tx) { rxFifoFullAtBegin = rxFifoFull; baud = b; rxPin = rx; txPin = tx; open = true; } size_t write(const uint8_t* d, size_t n) { if (open && out) out->append((const char*)d, n); return n; } void flush() {} void end() { open = false; rxFifoFull = 0; } int available() { return (open && in) ? (int)in->size() : 0; } long goodBaud = 0; int read() { byteReads++; if (!open || !in || in->empty()) return -1; int c = (unsigned char)(*in)[0]; in->erase(0, 1); if (goodBaud && baud != goodBaud) c = (c ^ 0x5A) | 0x80; return c; } void setRxBufferSize(size_t) {} int bulkReads = 0, byteReads = 0; size_t read(uint8_t* b, size_t n) { size_t k = 0; bulkReads++; while (k < n) { const int c = read(); if (c < 0) break; b[k++] = (uint8_t)c; } byteReads -= (int)k; return k; } void begin(long) {} void println(const char* s = "") { sim::serialLog.push_back(s); } void print(const char* s) { sim::serialLog.push_back(s); }
  void printf(const char* f, ...) { char b[600]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); sim::serialLog.push_back(b); } };
extern HardwareSerial Serial, Serial1, Serial2;
#ifndef MALLOC_CAP_INTERNAL
#define MALLOC_CAP_INTERNAL 0
namespace sim { extern size_t heapFree, heapBlock; }
inline size_t heap_caps_get_largest_free_block(int) { return sim::heapBlock; }
typedef void (*esp_alloc_failed_hook_t)(size_t, uint32_t, const char*);
inline int heap_caps_register_failed_alloc_callback(esp_alloc_failed_hook_t) { return 0; }
inline int esp_rom_printf(const char*, ...) { return 0; }
namespace sim { inline size_t psramFree = 12u << 20; }      // PSRAM ayrı sayılır (5.66: telsiz kaydının yeri)
inline size_t heap_caps_get_free_size(int caps) { return (caps & MALLOC_CAP_SPIRAM) ? sim::psramFree : sim::heapFree; }
inline void* heap_caps_calloc(size_t n, size_t sz, int) { return calloc(n, sz); }
#ifndef MALLOC_CAP_8BIT
#define MALLOC_CAP_8BIT 4
#endif
namespace sim { extern void* (*tlsCalloc)(size_t, size_t); }
#endif
struct EspClass { uint32_t getFreeHeap() { return 200 * 1024; } uint32_t getMinFreeHeap() { return 150 * 1024; } uint32_t getPsramSize() { return 16u * 1024 * 1024; } void restart(); };
extern EspClass ESP;
// FreeRTOS
#include <functional>
// (5.33) Deterministic tasks: only one thread runs at a time. A task runs while the main (test) thread waits at a barrier
// (simYield: after every loop() in run(), in the main thread's delay()) and until it waits again. See sim_impl.inc.
struct SimSem { void* owner = nullptr; int depth = 0; };
struct SimTask { int count = 0; bool parked = true, granted = false, dead = false; std::function<bool()> ready; const char* name = ""; };
bool simInTask(); void simTaskWait(const std::function<bool()>& ready); void simYield();
typedef SimSem* SemaphoreHandle_t; typedef SimTask* TaskHandle_t; typedef int BaseType_t; typedef uint32_t TickType_t;
#define pdTRUE 1
#define pdFALSE 0
#define portMAX_DELAY 0xFFFFFFFFu
#define pdMS_TO_TICKS(x) (x)
#include <deque>
#include <vector>
#ifndef pdPASS
#define pdPASS 1
#endif
struct SimQueue { std::mutex m; std::condition_variable cv; std::deque<std::vector<uint8_t>> q; size_t item, cap; };
typedef SimQueue* QueueHandle_t;
inline QueueHandle_t xQueueCreate(size_t n, size_t item) { SimQueue* q = new SimQueue(); q->item = item; q->cap = n; return q; }
inline BaseType_t xQueueSend(QueueHandle_t q, const void* p, TickType_t) { std::lock_guard<std::mutex> lk(q->m); if (q->q.size() >= q->cap) return 0; const uint8_t* b = (const uint8_t*)p; q->q.emplace_back(b, b + q->item); q->cv.notify_one(); return 1; }
inline BaseType_t xQueueReceive(QueueHandle_t q, void* p, TickType_t) { for (;;) { { std::lock_guard<std::mutex> lk(q->m); if (!q->q.empty()) { memcpy(p, q->q.front().data(), q->item); q->q.pop_front(); return 1; } }
    if (!simInTask()) return 0; simTaskWait([q] { std::lock_guard<std::mutex> lk(q->m); return !q->q.empty(); }); } }
inline BaseType_t xQueueReset(QueueHandle_t q) { std::lock_guard<std::mutex> lk(q->m); q->q.clear(); return 1; }
inline void vQueueDelete(QueueHandle_t q) { delete q; }
inline unsigned uxTaskGetStackHighWaterMark(void*) { return 3000; }
inline unsigned uxQueueMessagesWaiting(QueueHandle_t q) { std::lock_guard<std::mutex> lk(q->m); return (unsigned)q->q.size(); }
SemaphoreHandle_t xSemaphoreCreateMutex(); BaseType_t xSemaphoreTake(SemaphoreHandle_t, TickType_t); BaseType_t xSemaphoreGive(SemaphoreHandle_t);
uint32_t ulTaskNotifyTake(BaseType_t, TickType_t); BaseType_t xTaskNotifyGive(TaskHandle_t);
void vTaskDelete(void* t);
BaseType_t xTaskCreatePinnedToCore(void (*fn)(void*), const char* name, uint32_t stack, void* arg, int prio, TaskHandle_t* out, int core);
inline void vTaskDelay(TickType_t) {}
inline int xPortGetCoreID() { return 1; }

inline uint32_t esp_random() { static uint32_t s = 12345; s = s * 1664525u + 1013904223u; return s; }

// v5.20 eklentileri
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define taskENTER_CRITICAL(m) ((void)(m))
#define taskEXIT_CRITICAL(m) ((void)(m))
#define portENTER_CRITICAL(m) ((void)(m))
#define portEXIT_CRITICAL(m) ((void)(m))
#define taskENTER_CRITICAL_ISR(m) ((void)(m))
#define taskEXIT_CRITICAL_ISR(m) ((void)(m))
inline void yield() {}
typedef enum { ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW, ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT, ESP_RST_SDIO, ESP_RST_USB, ESP_RST_JTAG, ESP_RST_EFUSE, ESP_RST_PWR_GLITCH, ESP_RST_CPU_LOCKUP } esp_reset_reason_t;
inline esp_reset_reason_t esp_reset_reason() { return ESP_RST_POWERON; }
inline size_t heap_caps_get_minimum_free_size(int c) { return heap_caps_get_free_size(c) - 1000; }
#ifndef MALLOC_CAP_DMA
#define MALLOC_CAP_DMA 8
#endif
SemaphoreHandle_t xSemaphoreCreateRecursiveMutex(); BaseType_t xSemaphoreTakeRecursive(SemaphoreHandle_t, TickType_t); BaseType_t xSemaphoreGiveRecursive(SemaphoreHandle_t);
