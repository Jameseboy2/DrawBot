#pragma once

#include <Servo.h>

#include "BotState.h"
#include "NetworkManager.h"
#include "position/PositionManager.h"

class StateManager {
public:
    StateManager();

    [[nodiscard]] BotState get_bot_state() const;

    void set_bot_state(BotState bot_state);

    void handle_ready_button_pressed();

    void poll_server_if_due();

    void move_half_pulse();

private:
    void set_arm_extended(bool extended);

    void poll_server();

    BotState m_bot_state;
    NetworkManager m_network_manager;
    PositionManager m_position_manager;
    Servo m_arm_servo;
    bool m_arm_extended;
    unsigned long m_last_poll_time;

    CommandPage m_command_page_a;
    CommandPage m_command_page_b;
    bool m_using_page_a;
    bool m_needs_next_page;
    int m_next_page_number;
    bool m_reset_waiting_to_go_home;

    static int constexpr ARM_EXTENDED_DEGREES = 0;
    static int constexpr ARM_RETRACTED_DEGREES = 60;
};
