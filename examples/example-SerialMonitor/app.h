#pragma once

#include "core/U_core.h"

#include <string>

class SerialMonitorApp : public rigkit::IApp {
  public:
	SerialMonitorApp();
	void parseCommandLineArgs(const rigkit::CommandLineArgs& args) override;
	void setup() override;
	void update(float dt) override;
	void draw() override {}

  private:
	void bootstrapPacks();
	void setupUi();
	void maybeScreenshot(float dt);

	bool m_screenshot = false;
	bool m_screenshotRequested = false;
	float m_screenshotWait = 0.f;
	std::string m_screenshotPath;
};
