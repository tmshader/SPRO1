#include "wokwi-api.h"
#include <stdlib.h>
#include <stdbool.h>

typedef struct {
	pin_t io_pins[8];
	pin_t int_pin;
	uint8_t port_out;	// Output latch (1 = input/pullup, 0 = drive LOW)
	uint8_t pin_levels; // Cached physical pin states (1 = HIGH, 0 = LOW)
	uint8_t last_read;	// Reference state for /INT comparison
	bool int_active;
	bool writing;
} chip_state_t;

static inline uint8_t effective_port(const chip_state_t* chip) {
	return chip->port_out & chip->pin_levels;
}

static inline void set_int(chip_state_t* chip, bool active) {
	if (chip->int_active != active) {
		chip->int_active = active;
		pin_mode(chip->int_pin, active ? OUTPUT_LOW : INPUT);
	}
}

static void on_pin_change(void* user_data, pin_t pin, uint32_t value) {
	chip_state_t* chip = (chip_state_t*)user_data;

	for (uint8_t i = 0; i < 8; i++) {
		if (chip->io_pins[i] == pin) {
			if (value)
				chip->pin_levels |= (1u << i);
			else
				chip->pin_levels &= ~(1u << i);
			break;
		}
	}

	if (chip->writing) return;

	set_int(chip, effective_port(chip) != chip->last_read);
}

static bool on_i2c_connect(void* user_data, uint32_t address, bool read) {
	return true;
}

static uint8_t on_i2c_read(void* user_data) {
	chip_state_t* chip = (chip_state_t*)user_data;
	chip->last_read = effective_port(chip);
	set_int(chip, false);
	return chip->last_read;
}

static bool on_i2c_write(void* user_data, uint8_t data) {
	chip_state_t* chip = (chip_state_t*)user_data;
	uint8_t changed = chip->port_out ^ data;
	chip->port_out = data;

	if (changed) {
		chip->writing = true;
		for (uint8_t i = 0; i < 8; i++) {
			if (changed & (1u << i)) {
				bool high = (data & (1u << i)) != 0;
				pin_mode(chip->io_pins[i], high ? INPUT_PULLUP : OUTPUT_LOW);
				if (high) {
					if (pin_read(chip->io_pins[i]))
						chip->pin_levels |= (1u << i);
					else
						chip->pin_levels &= ~(1u << i);
				} else {
					chip->pin_levels &= ~(1u << i);
				}
			}
		}
		chip->writing = false;
	}

	chip->last_read = effective_port(chip);
	set_int(chip, false);
	return true;
}

void chip_init(void) {
	chip_state_t* chip = (chip_state_t*)malloc(sizeof(chip_state_t));
	chip->port_out = 0xFF;
	chip->pin_levels = 0xFF;
	chip->int_active = false;
	chip->writing = false;

	uint32_t base_attr = attr_init("base_addr", 0x38);
	uint32_t base_addr = attr_read(base_attr);

	const char* addr_names[3] = {"A0", "A1", "A2"};
	uint8_t addr_offset = 0;
	for (uint8_t i = 0; i < 3; i++) {
		pin_t ap = pin_init(addr_names[i], INPUT_PULLDOWN);
		if (pin_read(ap)) addr_offset |= (1u << i);
	}

	const char* io_names[8] = {"P0", "P1", "P2", "P3", "P4", "P5", "P6", "P7"};
	const pin_watch_config_t watch_cfg = {.edge = BOTH, .pin_change = on_pin_change, .user_data = chip};

	for (uint8_t i = 0; i < 8; i++) {
		chip->io_pins[i] = pin_init(io_names[i], INPUT_PULLUP);
		if (!pin_read(chip->io_pins[i])) {
			chip->pin_levels &= ~(1u << i);
		}
		pin_watch(chip->io_pins[i], &watch_cfg);
	}

	chip->int_pin = pin_init("INT", INPUT);
	chip->last_read = effective_port(chip);

	const i2c_config_t i2c_cfg = {.address = (base_addr & 0x78) | addr_offset,
								  .scl = pin_init("SCL", INPUT),
								  .sda = pin_init("SDA", INPUT),
								  .connect = on_i2c_connect,
								  .read = on_i2c_read,
								  .write = on_i2c_write,
								  .user_data = chip};
	i2c_init(&i2c_cfg);
}