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
    static auto last_button_press = millis();

    if (ready_button_pressed) {
        ready_button_pressed = false;

        const auto now = millis();
        if (now - last_button_press > 50) {
            last_button_press = now;
            state_manager.handle_ready_button_pressed();
        }
    }

    state_manager.poll_server_if_due();

    delay(1);
}

void IRAM_ATTR handle_ready_button() {
    ready_button_pressed = true;
}
