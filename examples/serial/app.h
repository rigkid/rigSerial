#pragma once

#include "core/U_core.h"

class SerialApp : public rigkit::IApp {
  public:
	SerialApp();
	void setup() override;
	void update(float) override {}
	void draw() override {}
};
