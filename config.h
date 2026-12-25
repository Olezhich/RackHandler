// parameter for debug compilation (for release should set 0)
#define DEBUG 0

// com config
#define BAUD_RATE 115200

// pin assignment
#define BUTTON_PIN 3

#define LED_PIN 6

#define RELAY_PIN1 4
#define RELAY_PIN2 5

// signal map
#define RELAY_ON LOW
#define RELAY_OFF HIGH

#define LED_ON HIGH
#define LED_OFF LOW

// integrator config
#define PRESSED_TRESHHOLD 14 // нажатие засчитывается, если оно было зафиксировано в 14 тиках
#define RELEASE_TRESHHOLD 2  // отпускание засчитывается, если оно было зафиксировано в 14 тиках

// timing config
#define SYS_RESET_PERIOD 7200000UL // полный сброс системы через 100 минут (при тиках периодом 1мс)

#define POWEROFF_TIMEOUT 5400000UL

#define LED_SLOW_THRESHOLD 1800000UL   // медленное моргание за 30 мин до выключения (при тиках периодом 1мс)
#define LED_FAST_THRESHOLD 900000UL    // быстрое моргание за 15 мин до выключения (при тиках периодом 1мс)

#define OUTPUT_PIN_STATE_UPDATE_PERIOD 10000UL // период через который обновляется кэш состояния пина

#if DEBUG
  #define TICK_PERIOD 25
  
  #define LED_BLINK_SLOW_DELTA (500UL * 10)
  #define LED_BLINK_FAST_DELTA (200UL * 10)

  #define SHORT_PRESS_MIN (100UL * 10)
  #define LONG_PRESS_MIN (1000UL * 10)
  #define LONG_PRESS_MAX (10000UL * 10)

#else
  #define TICK_PERIOD 250
  
  #define LED_BLINK_SLOW_DELTA 500UL
  #define LED_BLINK_FAST_DELTA 200UL

  #define SHORT_PRESS_MIN 100UL
  #define LONG_PRESS_MIN 1000UL
  #define LONG_PRESS_MAX 10000UL

#endif
