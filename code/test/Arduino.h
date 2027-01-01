// Mock version of the Arduino.h program to enable compilation of the test code

#ifndef Arduino_h
#define Arduino_h

#include <stdint.h>
#include <sys/time.h>
#include <cstddef>
#include <string>
#include <vector>

typedef float float32_t;
#define AudioInterrupts()
#define AudioNoInterrupts()
#define DMAMEM
#define FASTRUN
#define DEC 10
#define HEX 16

void digitalWrite(uint16_t pin, uint8_t val);
uint8_t digitalRead(uint16_t pin);
void pinMode(uint16_t pin, uint8_t val);
uint8_t getPinMode(uint16_t pin);

// Analog input (Teensy ADC). The tests set what each pin reads.
int analogRead(uint8_t pin);
void analogReadResolution(unsigned int bits);
void analogReadAveraging(unsigned int num);
void SetAnalogReadValue(uint8_t pin, int value);   // value returned by analogRead(pin)
unsigned int GetAnalogReadResolution(void);
unsigned int GetAnalogReadAveraging(void);
uint32_t GetAnalogReadCount(uint8_t pin);           // calls of analogRead(pin) so far
void ResetAnalogRead(void);                         // all pins 0, counts 0, 10 bits, averaging 4, no provider
// When set, analogRead(pin) returns provider(pin) instead of the stored value
// (a simulated circuit that answers from the state the firmware has set)
void SetAnalogReadProvider(int (*provider)(uint8_t pin));

// Interrupt functions
typedef void (*voidFuncPtr)(void);
void attachInterrupt(uint8_t interrupt, voidFuncPtr callback, int mode);
void detachInterrupt(uint8_t interrupt);
uint8_t digitalPinToInterrupt(uint8_t pin);

void StartMillis(void);
void AddMillisTime(uint64_t delta_ms);
void SetMillisTime(uint64_t time_ms);

// Time synchronization functions
typedef time_t (*getExternalTime)();
void setSyncProvider(getExternalTime getTimeFunction);

void cli(void);
void __disable_irq(void);
void __enable_irq(void);
void sei(void);
void delayMicroseconds(uint32_t usec);
int64_t millis(void);
uint32_t micros(void);
void MyDelay(unsigned long millisWait);
long map(long value, long fromLow, long fromHigh, long toLow, long toHigh);

// Arduino min/max functions - using inline functions to avoid conflicts with std::
// These will be available in the global namespace for Arduino compatibility
template<typename T1, typename T2>
inline auto min(T1 a, T2 b) -> decltype((a < b) ? a : b) {
    return (a < b) ? a : b;
}

template<typename T1, typename T2>
inline auto max(T1 a, T2 b) -> decltype((a > b) ? a : b) {
    return (a > b) ? a : b;
}

// Mock elapsedMicros class (Teensy-specific)
class elapsedMicros {
public:
    elapsedMicros(void) { _start = micros(); }
    elapsedMicros(uint32_t val) { _start = micros() - val; }
    elapsedMicros(const elapsedMicros &orig) { _start = orig._start; }
    operator uint32_t() const { return micros() - _start; }
    elapsedMicros& operator=(const elapsedMicros &rhs) { _start = rhs._start; return *this; }
    elapsedMicros& operator=(uint32_t val) { _start = micros() - val; return *this; }
    elapsedMicros& operator-=(uint32_t val) { _start += val; return *this; }
    elapsedMicros& operator+=(uint32_t val) { _start -= val; return *this; }
    elapsedMicros operator-(int val) const { elapsedMicros r(*this); r._start += val; return r; }
    elapsedMicros operator-(uint32_t val) const { elapsedMicros r(*this); r._start += val; return r; }
    elapsedMicros operator+(int val) const { elapsedMicros r(*this); r._start -= val; return r; }
    elapsedMicros operator+(uint32_t val) const { elapsedMicros r(*this); r._start -= val; return r; }
private:
    uint32_t _start;
};

// Mock IntervalTimer class (Teensy-specific)
class IntervalTimer {
public:
    IntervalTimer() : _callback(nullptr), _interval_us(0) {}

    bool begin(void (*callback)(void), uint32_t interval_us) {
        _callback = callback;
        _interval_us = interval_us;
        return true;
    }

    void end() {
        _callback = nullptr;
        _interval_us = 0;
    }

    void priority(uint8_t n) { (void)n; }

private:
    voidFuncPtr _callback;
    uint32_t _interval_us;
};

#define OUTPUT 1
#define INPUT 0
#define INPUT_PULLUP 2
#define HEX 16
#define BIN 2

// Interrupt modes
#define RISING 0
#define FALLING 1
#define CHANGE 2
#define LOW 0
#define HIGH 1

// Teensy 4.1 temperature monitor registers (mock)
// Use mock variables instead of hardware addresses to avoid segfault
extern uint32_t mock_TEMPMON_TEMPSENSE0;
extern uint32_t mock_TEMPMON_TEMPSENSE1;
extern uint32_t mock_HW_OCOTP_ANA1;

#define TEMPMON_TEMPSENSE0 mock_TEMPMON_TEMPSENSE0
#define TEMPMON_TEMPSENSE1 mock_TEMPMON_TEMPSENSE1
#define HW_OCOTP_ANA1 mock_HW_OCOTP_ANA1

// Note: initTempMon is declared in SDT.h and defined in Globals.cpp

#include <cstdio>
#include <cstdlib>

// PROGMEM macro for storing data in flash (mock - just stores in RAM)
#define PROGMEM

// Adafruit GFX font structures
typedef struct {
    uint16_t bitmapOffset;
    uint8_t width;
    uint8_t height;
    uint8_t xAdvance;
    int8_t xOffset;
    int8_t yOffset;
} GFXglyph;

typedef struct {
    uint8_t *bitmap;
    GFXglyph *glyph;
    uint8_t first;
    uint8_t last;
    uint8_t yAdvance;
} GFXfont;

// itoa function (not standard in C++)
inline char* itoa(int value, char* str, int base) {
    if (base == 10) {
        sprintf(str, "%d", value);
    } else if (base == 16) {
        sprintf(str, "%x", value);
    } else if (base == 2) {
        int i = 0;
        int temp = value;
        if (temp == 0) {
            str[i++] = '0';
        } else {
            while (temp > 0) {
                str[i++] = (temp % 2) ? '1' : '0';
                temp /= 2;
            }
            // Reverse the string
            for (int j = 0; j < i/2; j++) {
                char c = str[j];
                str[j] = str[i-j-1];
                str[i-j-1] = c;
            }
        }
        str[i] = '\0';
    }
    return str;
}

// ultoa function - converts unsigned long to string
inline char* ultoa(unsigned long value, char* str, int base) {
    if (base == 10) {
        sprintf(str, "%lu", value);
    } else if (base == 16) {
        sprintf(str, "%lx", value);
    } else if (base == 2) {
        int i = 0;
        unsigned long temp = value;
        if (temp == 0) {
            str[i++] = '0';
        } else {
            while (temp > 0) {
                str[i++] = (temp % 2) ? '1' : '0';
                temp /= 2;
            }
            // Reverse the string
            for (int j = 0; j < i/2; j++) {
                char c = str[j];
                str[j] = str[i-j-1];
                str[i-j-1] = c;
            }
        }
        str[i] = '\0';
    }
    return str;
}

class String;

class SerialClass {
public:
    std::vector<std::string> lines;
    void begin(uint32_t baud);
    void createFile(const char* filename);
    void closeFile();
    void print(const char*);
    void println(const char*);
    void println(void);
    void print(int);
    void println(int);
    void print(int64_t);
    void println(int64_t);
    void print(uint32_t);
    void println(uint32_t);
    void print(size_t);
    void println(size_t);
    void print(float);
    void println(float);
    void println(const String& s);
    void printf(const char* format, ...);
    uint32_t available(void);
    uint8_t read(void);
    uint32_t availableForWrite(void);
    void flush(void);
    void feedData(const char* data);
    void clearBuffer(void);
private:
    FILE* file = nullptr;
    std::vector<uint8_t> inputBuffer;
    size_t readIndex = 0;
};

extern SerialClass Serial;
extern SerialClass SerialUSB1;

// Mock Teensy3Clock (Real-time clock)
class Teensy3ClockClass {
public:
    time_t lastSet = 0;
    bool wasSet = false;
    time_t get() { return 1234567890; } // Return a fixed timestamp for testing
    void set(time_t t) { lastSet = t; wasSet = true; }
};

extern Teensy3ClockClass Teensy3Clock;

class String {
public:
    // Constructors and Destructor
    String();
    String(const char* c_str);
    String(const String& other);
    String(int val);
    String(int val, int base);
    String(unsigned int val);
    String(unsigned int val, int base);
    String(long val);
    String(long val, int base);
    String(float val);
    ~String();

    // Member functions
    size_t length() const;
    const char* c_str() const;
    void toCharArray(char* buffer, unsigned int bufferSize) const;
    int toInt() const;

    // Operator overloads
    String& operator=(const String& other);
    String operator+(const String& other) const;
    String operator+(const char* other) const;
    String& operator+=(const String& other);
    String& operator+=(const char* other);
    String substring(unsigned int from, unsigned int to) const;

private:
    char* _data;
};

// Free function to allow const char* + String
String operator+(const char* left, const String& right);

// F() macro for storing strings in flash memory (mock just returns the string)
#define F(str) str

#endif
