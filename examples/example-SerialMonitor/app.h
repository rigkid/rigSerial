#pragma once

#include "core/U_core.h"

#include <memory>
#include <string>

namespace spdlog {
namespace sinks {
class sink;
}
} // namespace spdlog

namespace rigkit {
class rigSerial;
}

class SerialMonitorApp : public rigkit::IApp {
  public:
	SerialMonitorApp();
	~SerialMonitorApp() override;
	void parseCommandLineArgs(const rigkit::CommandLineArgs& args) override;
	void setup() override;
	void update(float dt) override;
	void draw() override {}

  private:
	void bootstrapPacks();
	void setupUi();
	void maybeScreenshot(float dt);
	void detachSerialSink();

	rigkit::rigSerial* m_serial = nullptr;
	std::shared_ptr<spdlog::sinks::sink> m_serialSink;

	bool m_screenshot = false;
	bool m_screenshotRequested = false;
	float m_screenshotWait = 0.f;
	std::string m_screenshotPath;
};
