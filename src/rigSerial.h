#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "core/pack/IPack.h"
#include "ecs/MEcs.h"
#include "CSerial.h"
#include "SerialPort.h"

namespace rigkit {

/**
 * @brief Serial medium pack - port, `CSerial`, and a monitor window.
 * @details Trunk for protocol leaves (GRBL, Enttec). Handles stay here; the
 * POD is `rig.io.serial`. Device command vocabularies stay in the app or leaf.
 */
class rigSerial : public IPack {
  public:
	/** @brief Dock title (`###` id keeps the label stable across layouts). */
	static constexpr const char* kWindowTitle = "Serial Monitor###rigSerial.monitor";

	rigSerial();
	~rigSerial() override;

	bool init() override;
	void setup() override;
	void update(float deltaTime) override;
	void cleanup() override;
	void onUiAttached() override;

	entt::entity configEntity() const { return m_entity; }

	ecs::CSerial& serial();
	const ecs::CSerial& serial() const;

	serial::SerialPort& port() { return m_port; }
	const serial::SerialPort& port() const { return m_port; }

	/** @brief Device names from the OS. */
	static std::vector<std::string> listPorts();

	/** @brief Open or close from the current `CSerial` fields. */
	bool applyPort();

	bool isOpen() const { return m_port.isOpen(); }
	const std::string& lastError() const { return m_lastError; }

	/** @brief Write bytes. When @p logTx is true, the monitor shows a TX line. */
	bool write(std::string_view bytes, bool logTx = true);

	/** @brief Write one line; appends `\\n` when the text has no line ending. */
	bool writeLine(std::string_view text);

	const std::vector<std::string>& logLines() const { return m_log; }
	void clearLog();

	/** @brief Append a console note (no TX/RX prefix). */
	void note(std::string_view text);

  private:
	void ensureEntity();
	void ensureMonitorWindow();
	void appendLog(std::string_view text);
	void appendChunk(char prefix, std::string_view bytes, bool flushRemainder);
	void trimLog();

	entt::entity m_entity = entt::null;
	serial::SerialPort m_port;
	std::string m_lastError;
	std::string m_appliedPort;
	int m_appliedBaud = 0;
	bool m_appliedEnabled = false;
	std::vector<std::string> m_log;
	std::string m_rxCarry;
	static constexpr std::size_t kMaxLogLines = 2000;
};

} // namespace rigkit
