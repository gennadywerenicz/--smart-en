#pragma once

/*
 * Node: ESP32-C3, 5 inputs / 5 outputs.
 *
 * The C3 has few pins, so honestly about the conflicts:
 *  - GPIO2, GPIO8, GPIO9 are strapping pins; do not hang inputs/outputs on them;
 *    GPIO9 is the BOOT button, which is also the pairing button after startup.
 *  - GPIO18/19 are native USB, do not touch them.
 *  - GPIO20/21 are UART0. We use them as outputs; the console then
 *    stays on USB Serial/JTAG.
 *  - GPIO0/1 may be taken by the 32 kHz crystal on some boards:
 *    check your board before hanging outputs 4 and 5 there.
 *
 * Outputs go through a ULN2003 to relays. The ULN2003 is a relay driver,
 * not a power stage: the heater, pump and gates are switched by a relay/contactor
 * with a fuse and galvanic isolation, not by a Node transistor.
 */
#define NODE_IN_GPIOS   {GPIO_NUM_3, GPIO_NUM_4, GPIO_NUM_5, GPIO_NUM_6, GPIO_NUM_7}
#define NODE_OUT_GPIOS  {GPIO_NUM_10, GPIO_NUM_20, GPIO_NUM_21, GPIO_NUM_0, GPIO_NUM_1}
#define NODE_BIND_GPIO  GPIO_NUM_9
#define NODE_IO_COUNT   5
