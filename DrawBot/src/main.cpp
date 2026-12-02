#include "main.h"

#include "Pins.h"
#include "state/StateManager.h"

static volatile bool ready_button_pressed = false;
static volatile unsigned long last_button_edge_ms = 0;

void main_setup() {
    Serial.begin(115200);

    pinMode(Pins::DIR_1, OUTPUT);
    pinMode(Pins::DIR_2, OUTPUT);
    pinMode(Pins::PUL_1, OUTPUT);
    pinMode(Pins::PUL_2, OUTPUT);

    pinMode(Pins::READY_BUTTON, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(Pins::READY_BUTTON), handle_ready_button, FALLING);

    pinMode(Pins::READY_LED, OUTPUT);
    digitalWrite(Pins::READY_LED, HIGH); // off
}

void main_loop() {
    static auto state_manager = StateManager();
    static unsigned long last_bot_move = 0;

    if (ready_button_pressed) {
        ready_button_pressed = false;

        if (digitalRead(Pins::READY_BUTTON) == LOW) {
            state_manager.handle_ready_button_pressed();
        }
    }

    state_manager.poll_server_if_due();

    // This happening synchronously with the wifi code means that the bot will stutter/pause every so often
    // whenever it polls. Unfortunately, fixing this without hardware changes is non-trivial because the ESP8266
    // has poor library support, and we can't just disable the wifi while moving because we need to keep fetching
    // new command pages.
    // In practical terms, this mostly just means that we have to run the bot at about half the speed that we would
    // be able to otherwise.
    if (state_manager.get_bot_state() == BotState::Working || state_manager.get_bot_state() == BotState::Resetting) {
        const auto now = micros();
        const auto elapsed = now - last_bot_move;
        if (elapsed < PositionManager::PULSE_DELAY) {
            delayMicroseconds(PositionManager::PULSE_DELAY - elapsed);
        }
        last_bot_move = micros();

        state_manager.move_half_pulse();
    } else {
        delay(1);
    }
}

void IRAM_ATTR handle_ready_button() {
    const auto now = millis();
    if (now - last_button_edge_ms > 50) {
        ready_button_pressed = true;
    }
    last_button_edge_ms = now;
}
