#include "main.h"

#include "Pins.h"
#include "state/position/PositionManager.h"
#include "state/StateManager.h"

static volatile bool ready_button_pressed = false;

void main_setup() {
    Serial.begin(115200);

    pinMode(Pins::DIR_1, OUTPUT);
    pinMode(Pins::DIR_2, OUTPUT);
    pinMode(Pins::PUL_1, OUTPUT);
    pinMode(Pins::PUL_2, OUTPUT);
    pinMode(Pins::EN_1, OUTPUT);
    pinMode(Pins::EN_2, OUTPUT);

    pinMode(Pins::READY_BUTTON, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(Pins::READY_BUTTON), handle_ready_button, FALLING);

    pinMode(Pins::READY_LED, OUTPUT);
    digitalWrite(Pins::READY_LED, HIGH); // off

    // The drivers take at least 200ms to process the enable commands, but because we're waiting to connect to
    // the network and for the button to be pressed before doing anything, that won't be a problem.
    digitalWrite(Pins::EN_1, LOW);
    digitalWrite(Pins::EN_2, LOW);
}

void main_loop() {
    static auto state_manager = StateManager();
    static unsigned long last_button_press = 0;
    static unsigned long last_bot_move = 0;

    if (ready_button_pressed) {
        ready_button_pressed = false;

        const auto now = millis();
        if (now - last_button_press > 50) {
            last_button_press = now;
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
    if (state_manager.get_bot_state() == BotState::Working) {
        const auto now = micros();
        const auto elapsed = now - last_bot_move;
        if (elapsed < PositionManager::PULSE_DELAY) {
            delayMicroseconds(PositionManager::PULSE_DELAY - elapsed);
        }
        state_manager.move_half_pulse();
    } else {
        delay(1);
    }
}

void IRAM_ATTR handle_ready_button() {
    ready_button_pressed = true;
}
