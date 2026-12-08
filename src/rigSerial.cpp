#include "rigSerial.h"

#include "core/IMui.h"
#include "core/RigKitEngine.h"
#include "core/pack/PackRegistry.h"

#ifdef RIGKIT_HAS_RIGIMGUI
#include "MWindow.h"
#include "Mui.h"
#include "SerialMonitorWindow.h"
#endif

#include <spdlog/spdlog.h>

#include <memory>

namespace rigkit {

namespace {

constexpr const char* kEntityName = "serial";

} // namespace

rigSerial::rigSerial() : IPack("rigSerial") {}

rigSerial::~rigSerial() {
	cleanup();
}

bool rigSerial::init() {
	spdlog::info("[rigSerial] init");
	return true;
}

void rigSerial::ensureEntity() {
	auto* engine = getEngine();
	if (!engine || !engine->getECSManager()) {
		return;
	}
	auto* ecs = engine->getECSManager();
	if (m_entity != entt::null && ecs->registry().valid(m_entity)) {
		return;
	}
	if (auto existing = ecs->findEntity(kEntityName); existing != entt::null) {
		m_entity = existing;
	} else {
		m_entity = ecs->createEntity(kEntityName);
	}
	if (!ecs->hasComponent<ecs::CSerial>(m_entity)) {
		ecs->addComponent<ecs::CSerial>(m_entity, {});
	}
}

void rigSerial::setup() {
	auto* engine = getEngine();
	if (!engine || !engine->getECSManager()) {
		return;
	}
	auto* ecs = engine->getECSManager();
	ecs->registerComponent<ecs::CSerial>("Serial", true);
	ensureEntity();
	applyPort();
	ensureMonitorWindow();
	spdlog::info("[rigSerial] setup - port='{}' baud={}", serial().port, serial().baud);
}

void rigSerial::ensureMonitorWindow() {
#ifdef RIGKIT_HAS_RIGIMGUI
	auto* engine = getEngine();
	if (!engine) {
		return;
	}
	auto* ui = engine->getUiManager();
	if (!ui) {
		return;
	}
	auto* mui = dynamic_cast<Mui*>(ui);
	auto* wm = mui ? mui->getWindowManager() : nullptr;
	if (!wm) {
		return;
	}
	if (wm->getWindow<ImGuiPanel>(kWindowTitle)) {
		return;
	}
	wm->createWindow<SerialMonitorWindow>();
	wm->showWindow(kWindowTitle);
#endif
}

void rigSerial::onUiAttached() {
	ensureMonitorWindow();
}

void rigSerial::cleanup() {
	m_port.close();
	m_appliedPort.clear();
	m_appliedBaud = 0;
	m_appliedEnabled = false;
}

ecs::CSerial& rigSerial::serial() {
	ensureEntity();
	return getEngine()->getECSManager()->getComponent<ecs::CSerial>(m_entity);
}

const ecs::CSerial& rigSerial::serial() const {
	return const_cast<rigSerial*>(this)->serial();
}

std::vector<std::string> rigSerial::listPorts() {
	return serial::SerialPort::listPorts();
}

bool rigSerial::applyPort() {
	ensureEntity();
	const auto& cfg = serial();
	m_appliedPort = cfg.port;
	m_appliedBaud = cfg.baud;
	m_appliedEnabled = cfg.enabled;
	m_lastError.clear();

	if (!cfg.enabled) {
		m_port.close();
		return true;
	}
	if (!m_port.open(cfg.port, cfg.baud)) {
		m_lastError = m_port.lastError();
		spdlog::warn("[rigSerial] open failed: {}", m_lastError);
		return false;
	}
	appendLog("[open] " + cfg.port + " @ " + std::to_string(cfg.baud));
	return true;
}

bool rigSerial::write(std::string_view bytes, bool logTx) {
	if (!m_port.isOpen()) {
		m_lastError = "serial port is closed";
		return false;
	}
	if (!m_port.write(bytes)) {
		m_lastError = m_port.lastError();
		return false;
	}
	m_lastError.clear();
	if (logTx) {
		appendChunk('>', bytes, true);
	}
	return true;
}

bool rigSerial::writeLine(std::string_view text) {
	std::string line(text);
	if (line.empty() || (line.back() != '\n' && line.back() != '\r')) {
		line.push_back('\n');
	}
	return write(line, true);
}

void rigSerial::clearLog() {
	m_log.clear();
	m_rxCarry.clear();
}

void rigSerial::note(std::string_view text) {
	if (text.empty()) {
		return;
	}
	appendLog(text);
}

void rigSerial::appendLog(std::string_view text) {
	m_log.emplace_back(text);
	trimLog();
}

void rigSerial::appendChunk(char prefix, std::string_view bytes, bool flushRemainder) {
	if (flushRemainder) {
		std::string local(bytes);
		std::size_t start = 0;
		for (std::size_t i = 0; i < local.size(); ++i) {
			if (local[i] != '\n' && local[i] != '\r') {
				continue;
			}
			const std::string line = local.substr(start, i - start);
			if (!line.empty()) {
				appendLog(std::string(1, prefix) + " " + line);
			}
			if (local[i] == '\r' && i + 1 < local.size() && local[i + 1] == '\n') {
				++i;
			}
			start = i + 1;
		}
		if (start < local.size()) {
			appendLog(std::string(1, prefix) + " " + local.substr(start));
		}
		return;
	}

	m_rxCarry.append(bytes.begin(), bytes.end());
	std::size_t start = 0;
	for (std::size_t i = 0; i < m_rxCarry.size(); ++i) {
		if (m_rxCarry[i] != '\n' && m_rxCarry[i] != '\r') {
			continue;
		}
		const std::string line = m_rxCarry.substr(start, i - start);
		if (!line.empty()) {
			appendLog(std::string(1, prefix) + " " + line);
		}
		if (m_rxCarry[i] == '\r' && i + 1 < m_rxCarry.size() && m_rxCarry[i + 1] == '\n') {
			++i;
		}
		start = i + 1;
	}
	m_rxCarry = m_rxCarry.substr(start);
}

void rigSerial::trimLog() {
	if (m_log.size() <= kMaxLogLines) {
		return;
	}
	m_log.erase(m_log.begin(),
				m_log.begin() + static_cast<std::ptrdiff_t>(m_log.size() - kMaxLogLines));
}

void rigSerial::update(float) {
	ensureEntity();
	const auto& cfg = serial();
	if (cfg.enabled != m_appliedEnabled || cfg.port != m_appliedPort || cfg.baud != m_appliedBaud) {
		applyPort();
	}
	if (!m_port.isOpen()) {
		return;
	}
	const std::string chunk = m_port.readAvailable();
	if (!chunk.empty()) {
		appendChunk('<', chunk, false);
	}
}

} // namespace rigkit

namespace {
struct rigSerialRegistrar {
	rigSerialRegistrar() {
		rigkit::PackRegistry::instance().addFactory("rigSerial", []() {
			return std::shared_ptr<rigkit::IPack>(std::make_shared<rigkit::rigSerial>());
		});
	}
};
static rigSerialRegistrar rigSerial_auto_reg;
} // namespace
