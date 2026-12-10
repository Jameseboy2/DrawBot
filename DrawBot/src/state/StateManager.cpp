#include "StateManager.h"

#include <Arduino.h>

#include "../Pins.h"

StateManager::StateManager()
    : m_bot_state(BotState::AwaitingReadyButton),
      m_last_poll_time(millis()),
      m_using_page_a(true),
      m_needs_next_page(false),
      m_next_page_number(0),
      m_reset_waiting_to_go_home(false) {
    m_arm_servo.attach(Pins::ARM_SERVO);
    m_arm_extended = true;
    m_arm_servo.write(ARM_EXTENDED_DEGREES);
}

BotState StateManager::get_bot_state() const {
    return m_bot_state;
}

/// Sets the bot state, automatically updating the LED and the remote server.
void StateManager::set_bot_state(const BotState bot_state) {
    m_bot_state = bot_state;

    if (m_bot_state == BotState::AwaitingReadyButton) {
        digitalWrite(Pins::READY_LED, HIGH); // off
    } else {
        digitalWrite(Pins::READY_LED, LOW); // on
    }

    poll_server();
}

void StateManager::set_arm_extended(const bool extended) {
    if (extended && !m_arm_extended) {
        m_arm_extended = true;
        m_arm_servo.write(ARM_EXTENDED_DEGREES);
    } else if (!extended && m_arm_extended) {
        m_arm_extended = false;
        m_arm_servo.write(ARM_RETRACTED_DEGREES);
    }
}

void StateManager::handle_ready_button_pressed() {
    Serial.println("handle_ready_button_pressed");
    if (m_bot_state == BotState::AwaitingReadyButton) {
        set_bot_state(BotState::ReadyForJob);
    } else {
        set_bot_state(BotState::Resetting);
        m_reset_waiting_to_go_home = true;
    }
}

/// Poll the server if it's been long enough since the last time we did it that it's due for an update,
/// or if we need to fetch a new command page.
void StateManager::poll_server_if_due() {
    if (m_bot_state == BotState::Working && m_needs_next_page) {
        m_needs_next_page = false;
        m_last_poll_time = millis();

        CommandPage &inactive_page = m_using_page_a ? m_command_page_b : m_command_page_a;

        m_network_manager.request_command_page(m_next_page_number++, inactive_page);
    } else {
        unsigned long poll_interval_ms = 5000;
        if (m_bot_state == BotState::Working | m_bot_state == BotState::Resetting) {
            poll_interval_ms = 50000;
        }

        if (millis() - m_last_poll_time > poll_interval_ms) {
            poll_server();
        }
    }
}

void StateManager::poll_server() {
    m_last_poll_time = millis();

    if (m_bot_state == BotState::ReadyForJob) {
        m_command_page_a.clear();
        m_command_page_b.clear();
        m_network_manager.passive_poll_server(m_bot_state, &m_command_page_a);
        if (!m_command_page_a.empty()) {
            m_network_manager.request_command_page(1, m_command_page_b);
            m_using_page_a = true;
            m_next_page_number = 2;
            m_needs_next_page = false;
            set_bot_state(BotState::Working);
        }
    } else {
        m_network_manager.passive_poll_server(m_bot_state, nullptr);
    }
}

void StateManager::move_half_pulse() {
    if (m_bot_state == BotState::Resetting) {
        if (m_position_manager.movement_is_in_progress()) {
            m_position_manager.move_half_pulse();
        } else if (m_reset_waiting_to_go_home) {
            m_reset_waiting_to_go_home = false;
            set_arm_extended(true);
            m_position_manager.begin_move_to_home();
        } else {
            set_bot_state(BotState::AwaitingReadyButton);
        }
    }

    if (m_bot_state == BotState::Working) {
        if (!m_position_manager.movement_is_in_progress()) {
            CommandPage *current_page = m_using_page_a ? &m_command_page_a : &m_command_page_b;

            if (current_page->empty()) {
                m_needs_next_page = true;
                m_using_page_a = !m_using_page_a;
                current_page = m_using_page_a ? &m_command_page_a : &m_command_page_b;

                if (current_page->empty()) {
                    set_bot_state(BotState::Resetting);
                    set_arm_extended(true);
                    m_position_manager.begin_move_to_home();
                    m_position_manager.move_half_pulse();
                    return;
                }
            }

            const auto next_command = current_page->take_next_command();
            if (next_command == nullptr) {
                Serial.println("ERROR: StateManager::move_half_pulse: next_command is nullptr");
                set_bot_state(BotState::Resetting);
                set_arm_extended(true);
                m_position_manager.begin_move_to_home();
                m_position_manager.move_half_pulse();
                return;
            }

            const auto next_command_point = next_command->to_board_point(
                current_page->get_image_width(), current_page->get_image_height()
            );
            Serial.printf(
                "Starting command %c%i,%i (mapped: %.3f,%.3f)\n",
                next_command->type, next_command->x, next_command->y, next_command_point.x, next_command_point.y
            );

            if (next_command->type == 'M') {
                // Move
                set_arm_extended(true);
                m_position_manager.begin_move_to_point(next_command_point);
            } else if (next_command->type == 'L') {
                // Line
                if (m_arm_extended) {
                    set_arm_extended(false);
                    delay(1000); // wait for the carriage to stabilize
                }
                m_position_manager.begin_straight_move_to_point(next_command_point);
            } else {
                Serial.printf(
                    "ERROR: StateManager::move_half_pulse: next_command_type not supported (%c)\n",
                    next_command->type
                );
                return;
            }
        }

        m_position_manager.move_half_pulse();
    }
}
