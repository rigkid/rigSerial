#include "SerialMonitorWindow.h"

#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "UiDpi.h"
#include "rigSerial.h"

#if defined(RIGKIT_HAS_RIGIMGUI)
#include <imgui.h>
#endif

#include <cfloat>
#include <string>
#include <string_view>
#include <vector>

namespace rigkit {
namespace {

constexpr const char* kNoneLabel = "(none)";
constexpr const char* kBaudLabels[] = {"9600",	 "19200",  "38400", "57600",
									   "115200", "230400", "250000"};
constexpr const char* kLineEndingLabels[] = {"No line ending", "Newline", "Carriage return",
											 "Both NL + CR"};

/** Width of a uiChromeButton label (pad matches that helper). */
float chromeButtonWidth(const char* label) {
	const float pad = ImGui::GetStyle().FramePadding.y;
	return ImGui::CalcTextSize(label).x + pad * 2.f;
}

ImVec4 lineColor(std::string_view line) {
	if (line.empty()) {
		return ImGui::GetStyle().Colors[ImGuiCol_Text];
	}
	if (line.front() == '>') {
		return ImVec4(0.45f, 0.75f, 0.95f, 1.f); // TX
	}
	if (line.front() == '<') {
		return ImVec4(0.45f, 0.85f, 0.55f, 1.f); // RX
	}
	if (line.front() == ';') {
		return ImGui::GetStyle().Colors[ImGuiCol_TextDisabled];
	}
	if (line.rfind("[error]", 0) == 0 || line.rfind("[ERROR]", 0) == 0 ||
		line.rfind("[err]", 0) == 0) {
		return ImVec4(1.f, 0.4f, 0.35f, 1.f);
	}
	if (line.rfind("[warn]", 0) == 0 || line.rfind("[WARN]", 0) == 0 ||
		line.rfind("[warning]", 0) == 0) {
		return ImVec4(1.f, 0.85f, 0.35f, 1.f);
	}
	return ImGui::GetStyle().Colors[ImGuiCol_Text];
}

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

void SerialMonitorWindow::sendTypedLine() {
	auto* serialPack = pack();
	if (!serialPack || !serialPack->isOpen() || m_send[0] == '\0') {
		return;
	}
	std::string payload = m_send;
	switch (m_lineEnding) {
	case LineEnding::Nl:
		payload.push_back('\n');
		break;
	case LineEnding::Cr:
		payload.push_back('\r');
		break;
	case LineEnding::CrLf:
		payload.append("\r\n");
		break;
	case LineEnding::None:
	default:
		break;
	}
	serialPack->write(payload, true);
	m_send[0] = '\0';
	ImGui::SetKeyboardFocusHere(-1);
}

void SerialMonitorWindow::render() {
	ImGui::SetNextWindowSize(uiSize(520.f, 480.f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints(uiSize(280.f, 200.f), ImVec2(FLT_MAX, FLT_MAX));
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
		m_seededHelp = true;
	}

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

	const ImGuiStyle& st = ImGui::GetStyle();
	const char* openLabel = serialPack->isOpen() ? "Close" : "Open";
	const float portW = uiPx(140.f);
	const float baudW = uiPx(88.f);
	const float endingW = uiPx(140.f);
	const float openW = chromeButtonWidth(openLabel);
	const float scanW = chromeButtonWidth("Scan");
	const float clearW = chromeButtonWidth("Clear");
	const float baudBlock = ImGui::CalcTextSize("Baud").x + st.ItemSpacing.x + baudW;

	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted("Port");
	ImGui::SameLine();
	ImGui::SetNextItemWidth(portW);
	if (ImGui::Combo("##port", &m_selectedPort, items.data(), static_cast<int>(items.size()))) {
		cfg.port = selectedPortPath();
		if (cfg.enabled) {
			serialPack->applyPort();
		}
	}
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
		ImGui::SetTooltip("Serial port");
	}

	uiSameLineIfFits(baudBlock);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted("Baud");
	ImGui::SameLine();
	int baudIdx = baudPresetIndex(cfg.baud);
	ImGui::SetNextItemWidth(baudW);
	if (ImGui::Combo("##baud", &baudIdx, kBaudLabels, IM_ARRAYSIZE(kBaudLabels))) {
		cfg.baud = kBaudPresets[baudIdx];
		if (cfg.enabled) {
			serialPack->applyPort();
		}
	}

	uiSameLineIfFits(openW);
	if (!serialPack->isOpen()) {
		if (uiChromeButton("Open")) {
			cfg.port = selectedPortPath();
			cfg.baud = kBaudPresets[baudPresetIndex(cfg.baud)];
			cfg.enabled = !cfg.port.empty();
			serialPack->applyPort();
		}
	} else if (uiChromeButton("Close")) {
		cfg.enabled = false;
		serialPack->applyPort();
	}

	uiSameLineIfFits(scanW);
	if (uiChromeButton("Scan")) {
		refreshPorts();
	}

	uiSameLineIfFits(clearW);
	if (uiChromeButton("Clear")) {
		serialPack->clearLog();
		m_lastLogCount = 0;
	}

	ImGui::Checkbox("Autoscroll", &m_autoscroll);
	const float endingBlock = ImGui::CalcTextSize("Line ending").x + st.ItemSpacing.x + endingW;
	uiSameLineIfFits(endingBlock);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted("Line ending");
	ImGui::SameLine();
	int endingIdx = static_cast<int>(m_lineEnding);
	ImGui::SetNextItemWidth(endingW);
	if (ImGui::Combo("##ending", &endingIdx, kLineEndingLabels, IM_ARRAYSIZE(kLineEndingLabels))) {
		m_lineEnding = static_cast<LineEnding>(endingIdx);
	}

	if (serialPack->isOpen()) {
		ImGui::TextColored(ImVec4(0.45f, 0.85f, 0.55f, 1.f), "connected");
		ImGui::SameLine();
		ImGui::TextDisabled("%s @ %d", cfg.port.c_str(), cfg.baud);
	} else if (m_ports.empty() && m_orphanPath.empty()) {
		ImGui::TextDisabled("No ports - plug in USB, then Scan");
	} else {
		ImGui::TextDisabled("closed");
	}
	if (!serialPack->lastError().empty()) {
		ImGui::TextColored(ImVec4(1.f, 0.4f, 0.3f, 1.f), "%s", serialPack->lastError().c_str());
	}

	ImGui::Separator();

	// Same code-console look as LogWindow: black child, light text, H-scroll.
	const auto& lines = serialPack->logLines();
	ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.f, 0.f, 0.f, 1.f));
	if (ImGui::BeginChild("serial_log", ImVec2(0.f, 0.f), ImGuiChildFlags_Borders,
						  ImGuiWindowFlags_HorizontalScrollbar)) {
		if (lines.empty()) {
			ImGui::TextDisabled("; no traffic yet");
		} else {
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(st.ItemSpacing.x, 1.f));
			for (const auto& line : lines) {
				ImGui::PushStyleColor(ImGuiCol_Text, lineColor(line));
				ImGui::TextUnformatted(line.c_str());
				ImGui::PopStyleColor();
			}
			ImGui::PopStyleVar();
		}
		if (m_autoscroll && static_cast<int>(lines.size()) != m_lastLogCount) {
			ImGui::SetScrollHereY(1.f);
		}
		m_lastLogCount = static_cast<int>(lines.size());
	}
	ImGui::EndChild();
	ImGui::PopStyleColor();
}

void SerialMonitorWindow::renderFooter() {
	auto* serialPack = pack();
	if (!serialPack) {
		return;
	}

	const bool lineOpen = serialPack->isOpen();
	ImGui::BeginDisabled(!lineOpen);
	const float sendW = chromeButtonWidth("Send");
	ImGui::SetNextItemWidth(uiWidthMinus(sendW + ImGui::GetStyle().ItemSpacing.x));
	const bool enter =
		ImGui::InputText("##send", m_send, sizeof(m_send), ImGuiInputTextFlags_EnterReturnsTrue);
	uiSameLineIfFits(sendW);
	const bool clicked = uiChromeButton("Send");
	if ((enter || clicked) && m_send[0] != '\0') {
		sendTypedLine();
	}
	ImGui::EndDisabled();
}

} // namespace rigkit
