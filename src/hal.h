/* hal.h
    Shared low-level utilities for the hardware-facing layers.

    This file intentionally does not define a controller interface anymore.
    It only provides common pin enums used by the MCU and transport
    abstractions. Register-field helpers live in bitfield.h.

    (c) 2025 Mark Stanley, GPL-3.0-or-later
 */
#ifndef HAL_H
#define HAL_H

#include <stdint.h>

#if !defined(HAL_INPUT_PULLDOWN) && defined(INPUT_PULLDOWN)
#define HAL_INPUT_PULLDOWN INPUT_PULLDOWN
#elif !defined(HAL_INPUT_PULLDOWN) && defined(INPUT)
#define HAL_INPUT_PULLDOWN INPUT
#endif

enum pin_mode { PINMODE_INPUT, PINMODE_INPUT_PULLUP, PINMODE_INPUT_PULLDOWN, PINMODE_OUTPUT };
enum pin_level { PINLEVEL_LOW = 0, PINLEVEL_HIGH = 1 };

#endif // HAL_H
