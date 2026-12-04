#pragma once

#include "ImGuiPanel.h"

#include <string>
#include <vector>

namespace rigkit {

class rigSerial;

/**
 * @brief Dock panel for one `CSerial` port.
 * @details Same connection + console shape as the Plotter serial chrome, without
 * GRBL DRO / realtime / job buttons. Reads the pack through the engine. Send
 * sits in the window footer so a stretch log cannot clip it.
 */
class SerialMonitorWindow : public ImGuiPanel {
  public:
	SerialMonitorWindow();

	void render() override;
	void renderContents() override;
	void renderFooter() override;
	float footerHeight() const override;

  private:
	rigSerial* pack() const;
	void refreshPorts();
	void ensureSelectedInRange();
	void syncFromConfig(const std::string& path);
	int baudPresetIndex(int baud) const;
	const char* selectedPortPath() const;

	std::vector<std::string> m_ports;
	bool m_portsScanned = false;
	/// Combo index: 0 = (none); 1..n = m_ports; last may be orphan seed path.
	int m_selectedPort = 0;
	std::string m_orphanPath;
	char m_send[512]{};
	int m_lastLogCount = 0;
	bool m_seededHelp = false;

	static constexpr int kBaudPresets[] = {9600, 19200, 38400, 57600, 115200, 230400, 250000};
};

} // namespace rigkit
