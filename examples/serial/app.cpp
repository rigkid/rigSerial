#include "app.h"

#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigImGui/src/Mui.h"
#include "packs/rigImGui/src/rigImGui.h"
#include "packs/rigSerial/src/rigSerial.h"
#include "packs/rigSystems/src/rigSystems.h"

#include <spdlog/spdlog.h>

SerialApp::SerialApp() {
	window().width = 900;
	window().height = 560;
	window().title = "RigKit - serial";
	settings().appName = "serial";
}

void SerialApp::setup() {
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

	if (auto* mui = dynamic_cast<rigkit::Mui*>(m_engine->getUiManager())) {
		mui->addHostPanel(rigkit::HostPanel::Log);
		mui->addHostPanel(rigkit::HostPanel::Properties);
		mui->addHostPanel(rigkit::HostPanel::Windows);
		mui->setFirstRunHostDockLayout({rigkit::rigSerial::kWindowTitle});
	}

	m_engine->setClearColor(0.12f, 0.14f, 0.18f, 1.0f);
	spdlog::info("serial example - pick a port in Serial Monitor");
}
