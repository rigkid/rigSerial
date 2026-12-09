#include "SerialBaudLinux.h"

#if defined(__linux__)
#include <asm/ioctls.h>
#include <asm/termbits.h>
#include <cerrno>
#include <cstring>
#include <sys/ioctl.h>
#endif

namespace rigkit {
namespace serial {

bool setLinuxCustomBaud(int fd, int baud, std::string& outError) {
#if defined(__linux__) && defined(TCGETS2) && defined(TCSETS2) && defined(BOTHER)
	struct termios2 tio2{};
	if (::ioctl(fd, TCGETS2, &tio2) != 0) {
		outError = std::strerror(errno);
		return false;
	}
	tio2.c_cflag &= ~static_cast<tcflag_t>(CBAUD);
	tio2.c_cflag |= BOTHER;
	tio2.c_ispeed = static_cast<speed_t>(baud);
	tio2.c_ospeed = static_cast<speed_t>(baud);
	if (::ioctl(fd, TCSETS2, &tio2) != 0) {
		outError = std::strerror(errno);
		return false;
	}
	return true;
#else
	(void)fd;
	outError = "unsupported baud " + std::to_string(baud);
	return false;
#endif
}

} // namespace serial
} // namespace rigkit

