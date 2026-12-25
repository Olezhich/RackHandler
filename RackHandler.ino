#include <avr/wdt.h>
#include "config.h"

// #define DEBUG 0

// // config 

// #define BAUD_RATE 115200
// #define BUTTON_PIN 3
// #define LED_PIN 6
// #define RELAY_PIN1 4
// #define RELAY_PIN2 5

// #define PRESSED_TRESHHOLD 14
// #define RELEASE_TRESHHOLD 2

// #define RELAY_ON LOW
// #define RELAY_OFF HIGH

// #define POWEROFF_TIMEOUT 5400000UL

// #define LED_SLOW_THRESHOLD 1800000UL   // За 30 мин до выключения
// #define LED_FAST_THRESHOLD 900000UL    // За 15 мин до выключения

// #if DEBUG
//   #define TICK_PERIOD 25
  
//   #define LED_BLINK_SLOW_DELTA (500UL * 10)
//   #define LED_BLINK_FAST_DELTA (200UL * 10)

//    #define SHORT_PRESS_MIN (100UL * 10)
//   #define LONG_PRESS_MIN (1000UL * 10)
//   #define LONG_PRESS_MAX (10000UL * 10)
// #else
//   #define TICK_PERIOD 249
  
//   #define LED_BLINK_SLOW_DELTA 500UL
//   #define LED_BLINK_FAST_DELTA 200UL

//   #define SHORT_PRESS_MIN 100UL
//   #define LONG_PRESS_MIN 1000UL
//   #define LONG_PRESS_MAX 10000UL
// #endif


typedef struct{
  uint32_t SysTick;
  bool ButtonPressed;
  bool ButtonStateChanged;
  uint32_t PressTime;
  uint32_t ReleaseTime;
} ButtonState;

volatile ButtonState btn = {0};

volatile uint16_t ButtonIntegrator = 0x0;

uint32_t SystemOnTime = 0;

enum class SystemState : uint8_t { OFF, ON, FAULT };
SystemState CurrentState = SystemState::OFF;

bool led_blink(uint32_t delta, uint32_t current_time){
  return (current_time % delta) < (delta / 2);
}

void led_handler(bool led_state, uint32_t current_time){

  static bool current_state = LED_OFF;
  static uint32_t last_update = 0;

  if(led_state != current_state){
    current_state = led_state;
    digitalWrite(LED_PIN, current_state);
    last_update = current_time;
  }else if(abs(current_time - last_update) > OUTPUT_PIN_STATE_UPDATE_PERIOD){
    digitalWrite(LED_PIN, current_state);
    last_update = current_time;
  }
}

void relay_handler(bool relay_state, uint32_t current_time){

  static bool current_state = RELAY_ON; // в начальный момент на реле подается 0 - RELAY_ON
  static uint32_t last_update = 0;

  if(relay_state != current_state){
    current_state = relay_state;
    digitalWrite(RELAY_PIN1, current_state);
    digitalWrite(RELAY_PIN2, current_state);
    last_update = current_time;
  }else if(abs(current_time - last_update) > OUTPUT_PIN_STATE_UPDATE_PERIOD){
    digitalWrite(RELAY_PIN1, current_state);
    digitalWrite(RELAY_PIN2, current_state);
    last_update = current_time;
  }
}

void setup() {
  noInterrupts();

  TCCR1A = 0; //регистр управления для таймера 1
  TCCR1B = 0; //регистр управления для таймера 1
  TCNT1  = 0; //регитср аккумулятор для таймера 1

  OCR1A = TICK_PERIOD; //регистр сравнения для таймера 1, хранит целевое значение тиков, которое длолджно пройти до вызова прерывания

  TCCR1B |= (1 << WGM12); //режим CTC (Clear Timer on Compare), таймер досчитывает до числа определенного в OCR1A и сбразывается в 0, вызывая прерывание 

  TCCR1B |= (1 << CS11) | (1 << CS10); //выстявляются биты отвечающие за делитель частоты, в данном случае на 64

  TIMSK1 |= (1 << OCIE1A); //разрешает прерывание

  interrupts();  
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pinMode(RELAY_PIN1, OUTPUT);
  pinMode(RELAY_PIN2, OUTPUT);

  relay_handler(RELAY_OFF, 0);
  led_handler(LOW, 0);

  wdt_enable(WDTO_8S);

#if DEBUG
  Serial.begin(BAUD_RATE);
  Serial.println("___System ready___");
#endif
}

void loop() {
  // get context
  
  ButtonState ctx;
  
  noInterrupts();
  ctx.SysTick =  btn.SysTick;
  ctx.ButtonPressed = btn.ButtonPressed;
  ctx.ButtonStateChanged = btn.ButtonStateChanged;
  ctx.PressTime = btn.PressTime;
  ctx.ReleaseTime = btn.ReleaseTime;
  btn.ButtonStateChanged = false;
  interrupts(); 

  // полный сброс по таймеру

  if(CurrentState == SystemState::OFF && ctx.SysTick > SYS_RESET_PERIOD){
    CurrentState = SystemState::FAULT;
  }

  // watchdog reset

  if(CurrentState != SystemState::FAULT){
    wdt_reset();
  }

  if(CurrentState != SystemState::FAULT){


    bool relay_new_state = false;
    bool relay_state = false;

    // Обработка изменения состояния кнопки

    if(ctx.ButtonStateChanged){
      // Вся логика работает по факту отпускания кнопки
      if(!ctx.ButtonPressed){
        uint32_t PressDuration = ctx.ReleaseTime - ctx.PressTime;

        // Обработка короткого нажатия
        if(PressDuration > SHORT_PRESS_MIN && PressDuration <= LONG_PRESS_MIN){
          SystemOnTime = ctx.SysTick;
          #if DEBUG
          Serial.print("Timer Update: ");
          Serial.println(SystemOnTime);
          #endif
        // Обработка длинного нажатия
        }else if(PressDuration > LONG_PRESS_MIN){
          if(CurrentState == SystemState::OFF){
            CurrentState = SystemState::ON;
            //relay_handler(RELAY_ON);

            relay_new_state = true;
            relay_state = RELAY_ON;

            SystemOnTime = ctx.SysTick;
            #if DEBUG
            Serial.print("Relay ON: ");
            Serial.println(SystemOnTime);
            #endif
          }else{
            CurrentState = SystemState::OFF;

            relay_new_state = true;
            relay_state = RELAY_OFF;

            //relay_handler(RELAY_OFF);
            #if DEBUG
            Serial.print("Relay OFF: ");
            Serial.println(ctx.SysTick);
            #endif
          }
        // Обработка сверхкороткого нажатия
        }
      }
    }

    // Обработка таймера отключения
    uint32_t PassedTime = ctx.SysTick - SystemOnTime;
    
    if(CurrentState == SystemState::ON && PassedTime > POWEROFF_TIMEOUT){
      CurrentState = SystemState::OFF;

      relay_new_state = true;
      relay_state = RELAY_OFF;

      //relay_handler(RELAY_OFF);
      #if DEBUG
      Serial.print("Relay OFF: ");
      Serial.println(ctx.SysTick);
      #endif
    }

    // Обработка светодиода
    if(CurrentState != SystemState::ON){
      led_handler(LOW, ctx.SysTick);
    }else{
      uint32_t RemainingTime = POWEROFF_TIMEOUT - PassedTime;

      if(RemainingTime > LED_SLOW_THRESHOLD){
        led_handler(HIGH, ctx.SysTick);
      }else if(RemainingTime > LED_FAST_THRESHOLD){
        led_handler(led_blink(LED_BLINK_SLOW_DELTA, ctx.SysTick), ctx.SysTick);
      }else{
        led_handler(led_blink(LED_BLINK_FAST_DELTA, ctx.SysTick), ctx.SysTick);
      }
    }

    // Обработка реле
    if(relay_new_state){
      relay_handler(relay_state, ctx.SysTick);
    }
  }

}

ISR(TIMER1_COMPA_vect) {
  btn.SysTick++;

  uint8_t PinState = !digitalRead(BUTTON_PIN);

  ButtonIntegrator = (ButtonIntegrator << 1) | PinState;
  uint8_t ButtonSum = __builtin_popcount(ButtonIntegrator);
  bool NewState = false;
  
  if(ButtonSum >= PRESSED_TRESHHOLD){
    NewState = true;
  }else if(ButtonSum <= RELEASE_TRESHHOLD){
    NewState = false;
  }else{
    return;
  }

  if(NewState != btn.ButtonPressed){
    btn.ButtonPressed = NewState;
    btn.ButtonStateChanged = true;
    if(NewState == true){
      btn.PressTime = btn.SysTick;
    }else{
      btn.ReleaseTime = btn.SysTick;
    }
  }
  
}
