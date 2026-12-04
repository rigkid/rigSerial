#include "app.h"

#include "rendering/U_gladGlfw.h"
#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "core/util/AppPaths.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigImGui/src/Mui.h"
#include "packs/rigImGui/src/rigImGui.h"
#include "packs/rigSerial/src/rigSerial.h"
#include "packs/rigSystems/src/rigSystems.h"

#include <imgui_internal.h>

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <spdlog/spdlog.h>

SerialMonitorApp::SerialMonitorApp() {
	settings().appName = "example-SerialMonitor";
}

void SerialMonitorApp::parseCommandLineArgs(const rigkit::CommandLineArgs& args) {
	rigkit::IApp::parseCommandLineArgs(args);
	if (auto path = args.getValue("screenshot")) {
		m_screenshot = true;
		m_screenshotPath = *path;
	} else if (args.hasFlag("screenshot")) {
		m_screenshot = true;
	}
	if (args.hasFlag("help") || args.hasFlag("h")) {
		std::cout << "example-SerialMonitor - rigSerial console\n\n"
				  << "  --screenshot[=PATH]   Capture framebuffer PNG and exit\n"
				  << "  --help\n";
		std::exit(0);
	}
}

void SerialMonitorApp::bootstrapPacks() {
	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigSystems>();
	packs->registerPack<rigkit::rigImGui>();
	packs->registerPack<rigkit::rigSerial>();
	packs->initAll();
	packs->setupAll();
}

void SerialMonitorApp::setupUi() {
	auto* ui = m_engine->getUiManager();
	if (!ui) {
		spdlog::warn("example-SerialMonitor: no IMui - rigImGui failed to attach");
		return;
	}
	auto* mui = dynamic_cast<rigkit::Mui*>(ui);
	if (!mui) {
		return;
	}

	mui->setDockPassthroughCentral(false);
	mui->addHostPanel(rigkit::HostPanel::Log);
	mui->addHostPanel(rigkit::HostPanel::Properties);
	mui->addHostPanel(rigkit::HostPanel::Windows);

	mui->setDockLayoutBuilder([mui](ImGuiID dockspaceId) {
		ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockspaceId);
		if (!node) {
			return;
		}
		if (node->IsSplitNode()) {
			mui->setDockLayoutBuilder(nullptr);
			return;
		}
		const ImGuiViewport* vp = ImGui::GetMainViewport();
		ImGui::DockBuilderRemoveNode(dockspaceId);
		ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(dockspaceId, vp->WorkSize);

		ImGuiID center = 0, bottom = 0;
		ImGui::DockBuilderSplitNode(dockspaceId, ImGuiDir_Down, 0.22f, &bottom, &center);

		ImGui::DockBuilderDockWindow(rigkit::rigSerial::kWindowTitle, center);
		ImGui::DockBuilderDockWindow("Log", bottom);
		ImGui::DockBuilderFinish(dockspaceId);
		mui->setDockLayoutBuilder(nullptr);
	});

	if (auto* wm = mui->getWindowManager()) {
		wm->showWindow(rigkit::rigSerial::kWindowTitle);
		wm->showWindow("Log");
		wm->hideWindow("Windows");
		wm->hideWindow("Properties");
	}
}

void SerialMonitorApp::maybeScreenshot(float dt) {
	if (!m_screenshot || !m_engine) {
		return;
	}
	m_screenshotWait += dt;
	if (!m_screenshotRequested && m_screenshotWait >= 1.0f) {
		if (auto* mui = dynamic_cast<rigkit::Mui*>(m_engine->getUiManager())) {
			mui->requestExportPng();
			m_screenshotRequested = true;
		} else {
			spdlog::error("screenshot: no Mui");
			m_screenshot = false;
		}
		return;
	}
	if (!m_screenshotRequested || m_screenshotWait < 1.15f) {
		return;
	}

	namespace fs = std::filesystem;
	const fs::path exportDir = fs::path(AppPaths::getDataDir()) / "export";
	fs::path newest;
	std::error_code ec;
	fs::file_time_type newestTime{};
	bool have = false;
	if (fs::exists(exportDir, ec)) {
		for (const auto& entry : fs::directory_iterator(exportDir, ec)) {
			if (!entry.is_regular_file(ec) || entry.path().extension() != ".png") {
				continue;
			}
			const auto t = entry.last_write_time(ec);
			if (!have || t > newestTime) {
				newest = entry.path();
				newestTime = t;
				have = true;
			}
		}
	}
	if (!have) {
		spdlog::error("screenshot: no PNG in {}", exportDir.string());
		m_screenshot = false;
		if (auto* win = m_engine->getWindow()) {
			glfwSetWindowShouldClose(win, GLFW_TRUE);
		}
		std::exit(1);
	}

	fs::path dest = m_screenshotPath.empty() ? newest : fs::path(m_screenshotPath);
	if (!m_screenshotPath.empty()) {
		fs::create_directories(dest.parent_path(), ec);
		fs::copy_file(newest, dest, fs::copy_options::overwrite_existing, ec);
		if (ec) {
			spdlog::error("screenshot: copy failed - {}", ec.message());
			m_screenshot = false;
			std::exit(1);
		}
	}
	spdlog::info("screenshot wrote {}", dest.string());
	m_screenshot = false;
	if (auto* win = m_engine->getWindow()) {
		glfwSetWindowShouldClose(win, GLFW_TRUE);
	}
}

void SerialMonitorApp::setup() {
	spdlog::info("example-SerialMonitor - pick a port in Serial Monitor");
	m_engine->setClearColor(0.10f, 0.11f, 0.13f, 1.f);
	bootstrapPacks();
	setupUi();
}

void SerialMonitorApp::update(float dt) {
	maybeScreenshot(dt);
}
