
#pragma once
#include <stdint-gcc.h>
#include <stdbool.h>

extern void debug_init(void);

extern void debug_write(const char * str, ...);

extern void debug_text_at(uint_fast16_t x, uint_fast16_t y, const char * str);

extern void debug_switch_standard(const bool pal);


extern bool dont_scroll; // When enabled, the screen doesn't scroll (for memory card save file selection)

extern bool controller_input; // When enabled, debug_write does not display the repeat messages counter. This is so we can draw a blank line and then wait for controller input using vsync in debug_write.


