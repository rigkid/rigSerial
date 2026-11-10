#include "SerialMonitorWindow.h"

#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "UiDpi.h"
#include "rigSerial.h"

#include <imgui.h>

#include <algorithm>
#include <cfloat>

namespace rigkit {

SerialMonitorWindow::SerialMonitorWindow() : ImGuiPanel(rigSerial::kWindowTitle) {
	setCategory("I/O");
}

rigSerial* SerialMonitorWindow::pack() const {
	auto* engine = getEngine();
	if (!engine || !engine->getPackManager()) {
		return nullptr;
	}
	return engine->getPackManager()->getPack<rigSerial>().get();
}

void SerialMonitorWindow::refreshPorts() {
	m_ports = rigSerial::listPorts();
}

void SerialMonitorWindow::render() {
	ImGui::SetNextWindowSize(uiSize(440.f, 520.f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints(uiSize(300.f, 220.f), ImVec2(FLT_MAX, FLT_MAX));
	ImGuiPanel::render();
}

float SerialMonitorWindow::footerHeight() const {
	return ImGui::GetFrameHeightWithSpacing();
}

void SerialMonitorWindow::renderContents() {
	auto* serialPack = pack();
	if (!serialPack) {
		ImGui::TextDisabled("rigSerial not loaded");
		return;
	}

	auto& cfg = serialPack->serial();

	if (m_ports.empty()) {
		refreshPorts();
	}

	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted("Port");
	const float refreshW = uiTextButtonWidth("Refresh");
	ImGui::SetNextItemWidth(uiWidthMinus(refreshW + ImGui::GetStyle().ItemSpacing.x));
	if (ImGui::BeginCombo("##port", cfg.port.empty() ? "(none)" : cfg.port.c_str())) {
		if (ImGui::Selectable("(none)", cfg.port.empty())) {
			cfg.port.clear();
		}
		if (!cfg.port.empty() &&
			std::find(m_ports.begin(), m_ports.end(), cfg.port) == m_ports.end()) {
			if (ImGui::Selectable(cfg.port.c_str(), true)) {
			}
		}
		for (const auto& p : m_ports) {
			const bool selected = (p == cfg.port);
			if (ImGui::Selectable(p.c_str(), selected)) {
				cfg.port = p;
			}
			if (selected) {
				ImGui::SetItemDefaultFocus();
			}
		}
		ImGui::EndCombo();
	}
	uiSameLineIfFits(refreshW);
	if (ImGui::Button("Refresh")) {
		refreshPorts();
	}

	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted("Baud");
	ImGui::SetNextItemWidth(-1.f);
	ImGui::InputInt("##baud", &cfg.baud);
	if (cfg.baud < 1) {
		cfg.baud = 9600;
	}

	if (ImGui::Checkbox("Open", &cfg.enabled)) {
		serialPack->applyPort();
	}
	uiSameLineIfFits(ImGui::CalcTextSize("Closed").x);
	if (serialPack->isOpen()) {
		ImGui::TextUnformatted("connected");
	} else {
		ImGui::TextDisabled("closed");
	}
	if (!serialPack->lastError().empty()) {
		ImGui::TextWrapped("%s", serialPack->lastError().c_str());
	}

	if (ImGui::Button("Clear")) {
		serialPack->clearLog();
		m_lastLogCount = 0;
	}

	const auto& lines = serialPack->logLines();
	if (ImGui::BeginChild("serial_log", ImVec2(0.f, 0.f), true)) {
		for (const auto& line : lines) {
			ImGui::TextUnformatted(line.c_str());
		}
		if (static_cast<int>(lines.size()) != m_lastLogCount) {
			ImGui::SetScrollHereY(1.f);
			m_lastLogCount = static_cast<int>(lines.size());
		}
	}
	ImGui::EndChild();
}

void SerialMonitorWindow::renderFooter() {
	auto* serialPack = pack();
	if (!serialPack) {
		return;
	}

	const float sendW = uiTextButtonWidth("Send");
	ImGui::SetNextItemWidth(uiWidthMinus(sendW + ImGui::GetStyle().ItemSpacing.x));
	const bool enter =
		ImGui::InputText("##send", m_send, sizeof(m_send), ImGuiInputTextFlags_EnterReturnsTrue);
	uiSameLineIfFits(sendW);
	const bool clicked = ImGui::Button("Send");
	if ((enter || clicked) && m_send[0] != '\0') {
		serialPack->writeLine(m_send);
		m_send[0] = '\0';
		ImGui::SetKeyboardFocusHere(-1);
	}
}

} // namespace rigkit
