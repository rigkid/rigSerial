#pragma once

#include "ImGuiPanel.h"

#include <string>
#include <vector>

namespace rigkit {

class rigSerial;

/**
 * @brief Dock panel for one `CSerial` port.
 * @details Reads the pack through the engine. Protocol command names stay out.
 * Send sits in the window footer so a stretch log cannot clip it.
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

	std::vector<std::string> m_ports;
	char m_send[512]{};
	int m_lastLogCount = 0;
};

} // namespace rigkit
