#pragma once

#include <string>
#include <vector>

#include "ecs/PropertyReflection.h"

namespace rigkit {
namespace ecs {

/**
 * @brief Serial port identity - data only.
 * @details Speaks `rig.io.serial`. Byte buffers and OS handles live in
 * **rigSerial** transport code, never here.
 */
struct CSerial {
	std::string port;
	int baud = 9600;
	bool enabled = false;

	std::vector<sProp> GetProperties() {
		return {{0, "Port", EPT_STRING, &port},
				{1, "Baud", EPT_INT, &baud},
				{2, "Enabled", EPT_BOOL, &enabled}};
	}
};

} // namespace ecs
} // namespace rigkit
