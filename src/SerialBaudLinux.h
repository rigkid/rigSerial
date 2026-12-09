#pragma once

#include <string>

namespace rigkit {
namespace serial {

/**
 * @brief Configure an arbitrary baud rate (for example 250000) via Linux termios2 / BOTHER.
 * @details Isolated in its own TU so `<asm/termbits.h>` never collides with `<termios.h>`.
 * Returns false with an error message on non-Linux hosts or if the kernel rejects the rate.
 */
bool setLinuxCustomBaud(int fd, int baud, std::string& outError);

} // namespace serial
} // namespace rigkit

