#include "SerialMonitorWindow.h"

#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "UiDpi.h"
#include "rigSerial.h"

#include <imgui.h>

#include <cfloat>
#include <vector>

namespace rigkit {
namespace {

constexpr const char* kNoneLabel = "(none)";
constexpr const char* kBaudLabels[] = {"9600",	 "19200",  "38400", "57600",
									   "115200", "230400", "250000"};

} // namespace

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

void SerialMonitorWindow::syncFromConfig(const std::string& path) {
	if (path.empty()) {
		m_selectedPort = 0;
		m_orphanPath.clear();
		return;
	}
	for (int i = 0; i < static_cast<int>(m_ports.size()); ++i) {
		if (m_ports[static_cast<size_t>(i)] == path) {
			m_selectedPort = i + 1;
			m_orphanPath.clear();
			return;
		}
	}
	m_orphanPath = path;
	m_selectedPort = 1 + static_cast<int>(m_ports.size());
}

void SerialMonitorWindow::refreshPorts() {
	auto* serialPack = pack();
	const std::string keep = selectedPortPath()
								 ? selectedPortPath()
								 : (serialPack ? serialPack->serial().port : std::string{});
	m_ports = rigSerial::listPorts();
	m_portsScanned = true;
	syncFromConfig(keep);
}

void SerialMonitorWindow::ensureSelectedInRange() {
	const int count = 1 + static_cast<int>(m_ports.size()) + (m_orphanPath.empty() ? 0 : 1);
	if (m_selectedPort < 0 || m_selectedPort >= count) {
		m_selectedPort = 0;
	}
}

const char* SerialMonitorWindow::selectedPortPath() const {
	if (m_selectedPort <= 0) {
		return "";
	}
	const int deviceIdx = m_selectedPort - 1;
	if (deviceIdx >= 0 && deviceIdx < static_cast<int>(m_ports.size())) {
		return m_ports[static_cast<size_t>(deviceIdx)].c_str();
	}
	if (!m_orphanPath.empty() && deviceIdx == static_cast<int>(m_ports.size())) {
		return m_orphanPath.c_str();
	}
	return "";
}

int SerialMonitorWindow::baudPresetIndex(int baud) const {
	for (int i = 0; i < static_cast<int>(sizeof(kBaudPresets) / sizeof(kBaudPresets[0])); ++i) {
		if (kBaudPresets[i] == baud) {
			return i;
		}
	}
	return 0; // 9600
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

	if (!m_portsScanned) {
		refreshPorts();
		syncFromConfig(cfg.port);
	}
	if (!m_seededHelp && serialPack->logLines().empty()) {
		serialPack->note("; pick a port, Open, then Send a line");
		serialPack->note("; Scan refreshes the OS device list");
		m_seededHelp = true;
	}

	const ImGuiStyle& st = ImGui::GetStyle();
	const char* openLabel = serialPack->isOpen() ? "Close" : "Open";
	const float openW = ImGui::CalcTextSize(openLabel).x + st.FramePadding.x * 2.f;
	const float scanW = ImGui::CalcTextSize("Scan").x + st.FramePadding.x * 2.f;

	ensureSelectedInRange();

	std::vector<std::string> labels;
	labels.reserve(2 + m_ports.size());
	labels.emplace_back(kNoneLabel);
	for (const auto& p : m_ports) {
		labels.push_back(p);
	}
	if (!m_orphanPath.empty()) {
		labels.push_back(m_orphanPath + " (not found)");
	}
	std::vector<const char*> items;
	items.reserve(labels.size());
	for (const auto& s : labels) {
		items.push_back(s.c_str());
	}

	ImGui::SetNextItemWidth(-scanW - st.ItemSpacing.x);
	if (ImGui::Combo("##port", &m_selectedPort, items.data(), static_cast<int>(items.size()))) {
		cfg.port = selectedPortPath();
		if (cfg.enabled) {
			serialPack->applyPort();
		}
	}
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
		ImGui::SetTooltip("Serial port");
	}
	ImGui::SameLine();
	if (ImGui::Button("Scan")) {
		refreshPorts();
	}

	if (m_ports.empty() && m_orphanPath.empty()) {
		ImGui::TextDisabled("No ports - plug in USB");
	}

	int baudIdx = baudPresetIndex(cfg.baud);
	ImGui::SetNextItemWidth(-openW - st.ItemSpacing.x);
	if (ImGui::Combo("##baud", &baudIdx, kBaudLabels, IM_ARRAYSIZE(kBaudLabels))) {
		cfg.baud = kBaudPresets[baudIdx];
		if (cfg.enabled) {
			serialPack->applyPort();
		}
	}
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
		ImGui::SetTooltip("Baud");
	}
	ImGui::SameLine();
	if (!serialPack->isOpen()) {
		if (ImGui::Button("Open")) {
			cfg.port = selectedPortPath();
			cfg.baud = kBaudPresets[baudPresetIndex(cfg.baud)];
			cfg.enabled = !cfg.port.empty();
			serialPack->applyPort();
		}
	} else if (ImGui::Button("Close")) {
		cfg.enabled = false;
		serialPack->applyPort();
	}

	if (serialPack->isOpen()) {
		ImGui::TextColored(ImVec4(0.45f, 0.85f, 0.55f, 1.f), "connected");
		ImGui::SameLine();
		ImGui::TextDisabled("%s @ %d", cfg.port.c_str(), cfg.baud);
	} else {
		ImGui::TextDisabled("closed");
	}
	if (!serialPack->lastError().empty()) {
		ImGui::TextColored(ImVec4(1.f, 0.4f, 0.3f, 1.f), "%s", serialPack->lastError().c_str());
	}

	ImGui::Separator();
	if (ImGui::SmallButton("Clear console")) {
		serialPack->clearLog();
		m_lastLogCount = 0;
	}

	const auto& lines = serialPack->logLines();
	if (ImGui::BeginChild("serial_log", ImVec2(0.f, 0.f), true)) {
		if (lines.empty()) {
			ImGui::TextDisabled("; no traffic yet");
		} else {
			for (const auto& line : lines) {
				ImGui::TextUnformatted(line.c_str());
			}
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

	const bool lineOpen = serialPack->isOpen();
	ImGui::BeginDisabled(!lineOpen);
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
	ImGui::EndDisabled();
}

} // namespace rigkit
