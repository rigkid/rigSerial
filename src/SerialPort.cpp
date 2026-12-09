#include "SerialPort.h"

#include "SerialBaudLinux.h"

#include <algorithm>
#include <cstring>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace rigkit {
namespace serial {
namespace {

#ifdef _WIN32

DWORD winBaud(int baud) {
	switch (baud) {
	case 110:
		return CBR_110;
	case 300:
		return CBR_300;
	case 600:
		return CBR_600;
	case 1200:
		return CBR_1200;
	case 2400:
		return CBR_2400;
	case 4800:
		return CBR_4800;
	case 9600:
		return CBR_9600;
	case 14400:
		return CBR_14400;
	case 19200:
		return CBR_19200;
	case 38400:
		return CBR_38400;
	case 57600:
		return CBR_57600;
	case 115200:
		return CBR_115200;
	case 128000:
		return CBR_128000;
	case 256000:
		return CBR_256000;
	default:
		return static_cast<DWORD>(baud);
	}
}

std::string lastWinError() {
	const DWORD err = GetLastError();
	if (err == 0) {
		return "unknown Windows serial error";
	}
	char buf[256];
	const DWORD n = FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
								   nullptr, err, 0, buf, sizeof(buf), nullptr);
	if (n == 0) {
		return "Windows error " + std::to_string(err);
	}
	std::string text(buf, n);
	while (!text.empty() && (text.back() == '\n' || text.back() == '\r' || text.back() == ' ')) {
		text.pop_back();
	}
	return text;
}

std::string winDevicePath(const std::string& path) {
	if (path.rfind("\\\\.\\", 0) == 0) {
		return path;
	}
	return "\\\\.\\" + path;
}

#else

speed_t posixBaud(int baud, bool& ok) {
	ok = true;
	switch (baud) {
	case 50:
		return B50;
	case 75:
		return B75;
	case 110:
		return B110;
	case 134:
		return B134;
	case 150:
		return B150;
	case 200:
		return B200;
	case 300:
		return B300;
	case 600:
		return B600;
	case 1200:
		return B1200;
	case 1800:
		return B1800;
	case 2400:
		return B2400;
	case 4800:
		return B4800;
	case 9600:
		return B9600;
	case 19200:
		return B19200;
	case 38400:
		return B38400;
	case 57600:
		return B57600;
	case 115200:
		return B115200;
#ifdef B230400
	case 230400:
		return B230400;
#endif
#ifdef B460800
	case 460800:
		return B460800;
#endif
#ifdef B921600
	case 921600:
		return B921600;
#endif
	default:
		ok = false;
		return B9600;
	}
}

bool looksLikeSerialName(const std::string& name) {
	static const char* prefixes[] = {"ttyUSB", "ttyACM", "ttyAMA", "ttyS",
									 "serial", "cu.",	 "rfcomm"};
	for (const char* p : prefixes) {
		if (name.rfind(p, 0) == 0) {
			return true;
		}
	}
	return false;
}

void collectDevPrefix(const char* dir, std::vector<std::string>& out) {
	DIR* d = opendir(dir);
	if (!d) {
		return;
	}
	while (dirent* ent = readdir(d)) {
		const std::string name = ent->d_name;
		if (name == "." || name == "..") {
			continue;
		}
		if (!looksLikeSerialName(name)) {
			continue;
		}
		out.push_back(std::string(dir) + "/" + name);
	}
	closedir(d);
}

void collectAllEntries(const char* dir, std::vector<std::string>& out) {
	DIR* d = opendir(dir);
	if (!d) {
		return;
	}
	while (dirent* ent = readdir(d)) {
		const std::string name = ent->d_name;
		if (name == "." || name == "..") {
			continue;
		}
		out.push_back(std::string(dir) + "/" + name);
	}
	closedir(d);
}

#endif

} // namespace

SerialPort::SerialPort() = default;

SerialPort::~SerialPort() {
	close();
}

std::vector<std::string> SerialPort::listPorts() {
	std::vector<std::string> ports;
#ifdef _WIN32
	HKEY key = nullptr;
	if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &key) !=
		ERROR_SUCCESS) {
		return ports;
	}
	for (DWORD i = 0;; ++i) {
		char name[256];
		char value[256];
		DWORD nameLen = sizeof(name);
		DWORD valueLen = sizeof(value);
		DWORD type = 0;
		const LSTATUS st = RegEnumValueA(key, i, name, &nameLen, nullptr, &type,
										 reinterpret_cast<LPBYTE>(value), &valueLen);
		if (st == ERROR_NO_MORE_ITEMS) {
			break;
		}
		if (st != ERROR_SUCCESS) {
			break;
		}
		if (type == REG_SZ && valueLen > 0) {
			ports.emplace_back(value);
		}
	}
	RegCloseKey(key);
#else
	collectDevPrefix("/dev", ports);
	collectAllEntries("/dev/serial/by-id", ports);
#endif
	std::sort(ports.begin(), ports.end());
	ports.erase(std::unique(ports.begin(), ports.end()), ports.end());
	return ports;
}

void SerialPort::setError(const std::string& message) {
	m_lastError = message;
}

bool SerialPort::open(const std::string& path, int baud) {
	close();
	m_lastError.clear();
	if (path.empty()) {
		setError("empty serial port");
		return false;
	}
	if (baud <= 0) {
		setError("baud must be positive");
		return false;
	}

#ifdef _WIN32
	const std::string device = winDevicePath(path);
	HANDLE handle = CreateFileA(device.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
								OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (handle == INVALID_HANDLE_VALUE) {
		setError(lastWinError());
		return false;
	}

	DCB dcb{};
	dcb.DCBlength = sizeof(dcb);
	if (!GetCommState(handle, &dcb)) {
		setError(lastWinError());
		CloseHandle(handle);
		return false;
	}
	dcb.BaudRate = winBaud(baud);
	dcb.ByteSize = 8;
	dcb.Parity = NOPARITY;
	dcb.StopBits = ONESTOPBIT;
	dcb.fBinary = TRUE;
	dcb.fDtrControl = DTR_CONTROL_ENABLE;
	dcb.fRtsControl = RTS_CONTROL_ENABLE;
	if (!SetCommState(handle, &dcb)) {
		setError(lastWinError());
		CloseHandle(handle);
		return false;
	}

	COMMTIMEOUTS timeouts{};
	timeouts.ReadIntervalTimeout = MAXDWORD;
	timeouts.ReadTotalTimeoutMultiplier = 0;
	timeouts.ReadTotalTimeoutConstant = 0;
	timeouts.WriteTotalTimeoutMultiplier = 0;
	timeouts.WriteTotalTimeoutConstant = 200;
	if (!SetCommTimeouts(handle, &timeouts)) {
		setError(lastWinError());
		CloseHandle(handle);
		return false;
	}

	m_handle = handle;
#else
	bool baudOk = false;
	const speed_t speed = posixBaud(baud, baudOk);
#if !defined(__linux__)
	if (!baudOk) {
		setError("unsupported baud " + std::to_string(baud));
		return false;
	}
#endif

	const int fd = ::open(path.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
	if (fd < 0) {
		setError(std::strerror(errno));
		return false;
	}

	termios tio{};
	if (tcgetattr(fd, &tio) != 0) {
		setError(std::strerror(errno));
		::close(fd);
		return false;
	}
	cfmakeraw(&tio);
	cfsetispeed(&tio, baudOk ? speed : B9600);
	cfsetospeed(&tio, baudOk ? speed : B9600);
	tio.c_cflag |= (CLOCAL | CREAD);
	tio.c_cflag &= ~static_cast<tcflag_t>(PARENB | CSTOPB | CSIZE);
	tio.c_cflag |= CS8;
	tio.c_cc[VMIN] = 0;
	tio.c_cc[VTIME] = 0;
	if (tcsetattr(fd, TCSANOW, &tio) != 0) {
		setError(std::strerror(errno));
		::close(fd);
		return false;
	}
	if (!baudOk) {
		std::string baudErr;
		if (!setLinuxCustomBaud(fd, baud, baudErr)) {
			setError(baudErr);
			::close(fd);
			return false;
		}
	}

	m_fd = fd;
#endif

	m_path = path;
	m_baud = baud;
	return true;
}

void SerialPort::close() {
#ifdef _WIN32
	if (m_handle) {
		CloseHandle(static_cast<HANDLE>(m_handle));
		m_handle = nullptr;
	}
#else
	if (m_fd >= 0) {
		::close(m_fd);
		m_fd = -1;
	}
#endif
	m_path.clear();
	m_baud = 0;
}

bool SerialPort::isOpen() const {
#ifdef _WIN32
	return m_handle != nullptr;
#else
	return m_fd >= 0;
#endif
}

bool SerialPort::write(std::string_view bytes) {
	if (!isOpen()) {
		setError("serial port is closed");
		return false;
	}
	if (bytes.empty()) {
		return true;
	}

	size_t off = 0;
#ifdef _WIN32
	while (off < bytes.size()) {
		DWORD written = 0;
		if (!WriteFile(static_cast<HANDLE>(m_handle), bytes.data() + off,
					   static_cast<DWORD>(bytes.size() - off), &written, nullptr)) {
			setError(lastWinError());
			return false;
		}
		if (written == 0) {
			setError("serial write stalled");
			return false;
		}
		off += static_cast<size_t>(written);
	}
#else
	while (off < bytes.size()) {
		const ssize_t n = ::write(m_fd, bytes.data() + off, bytes.size() - off);
		if (n < 0) {
			if (errno == EAGAIN || errno == EWOULDBLOCK) {
				continue;
			}
			setError(std::strerror(errno));
			return false;
		}
		if (n == 0) {
			setError("serial write stalled");
			return false;
		}
		off += static_cast<size_t>(n);
	}
#endif
	return true;
}

bool SerialPort::write(const void* data, size_t len) {
	if (len == 0) {
		return true;
	}
	if (!data) {
		setError("null serial write");
		return false;
	}
	return write(std::string_view(static_cast<const char*>(data), len));
}

std::string SerialPort::readAvailable() {
	if (!isOpen()) {
		return {};
	}

	char buf[1024];
#ifdef _WIN32
	DWORD n = 0;
	if (!ReadFile(static_cast<HANDLE>(m_handle), buf, sizeof(buf), &n, nullptr)) {
		setError(lastWinError());
		return {};
	}
	return n > 0 ? std::string(buf, n) : std::string{};
#else
	const ssize_t n = ::read(m_fd, buf, sizeof(buf));
	if (n < 0) {
		if (errno == EAGAIN || errno == EWOULDBLOCK) {
			return {};
		}
		setError(std::strerror(errno));
		return {};
	}
	return n > 0 ? std::string(buf, static_cast<size_t>(n)) : std::string{};
#endif
}

} // namespace serial
} // namespace rigkit
