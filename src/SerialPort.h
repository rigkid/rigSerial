#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace rigkit {
namespace serial {

/**
 * @brief One OS serial handle - not a component.
 * @details Windows COM and POSIX termios. List + open/read/write stay here so
 * protocol packs (GRBL, Enttec) do not own a second port layer.
 */
class SerialPort {
  public:
	SerialPort();
	~SerialPort();

	SerialPort(const SerialPort&) = delete;
	SerialPort& operator=(const SerialPort&) = delete;

	/** @brief Device paths / COM names the OS currently exposes. */
	static std::vector<std::string> listPorts();

	bool open(const std::string& path, int baud);
	void close();
	bool isOpen() const;

	/** @brief Write raw bytes. @return false if the port is closed or the write failed. */
	bool write(std::string_view bytes);

	/** @brief Write a binary buffer (DMX / realtime bytes). */
	bool write(const void* data, size_t len);

	/** @brief Non-blocking drain of whatever is waiting. Empty when nothing is ready. */
	std::string readAvailable();

	const std::string& lastError() const { return m_lastError; }
	const std::string& path() const { return m_path; }
	int baud() const { return m_baud; }

  private:
	void setError(const std::string& message);

	std::string m_path;
	int m_baud = 0;
	std::string m_lastError;
#ifdef _WIN32
	void* m_handle = nullptr;
#else
	int m_fd = -1;
#endif
};

} // namespace serial
} // namespace rigkit
