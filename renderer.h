// renderer.h
#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include "upgradeship.h"

class Renderer {
public:
	Renderer() {
		// Set progress bar char depending on platform
#ifdef _WIN32
		actionProgressChar = "\xDB"; // Windows uses old extended ASCII block character for action
		// progress because utf8 is inconsistent across terminals
#elif __linux__ || __APPLE__
		actionProgressChar = "\xe2\x96\x88"; // Linux uses utf8 full block character for action progress
#else 
		actionProgressChar = "#"; // Default to hash for any other platform
#endif
	}
	void render(const UpgradeShip& ship);

	void setConfig(ConfigLoader configNew) {
		config = configNew;
	}

private:
	// Print helper functions
	void printShip(const UpgradeShip& ship);
	std::string printShipHelper(const UpgradeShip& ship, UpgradeShip::ModuleType type, int idx, int idy);
	void printResources(const UpgradeShip & ship);

	// For moving the cursor in the grid display
	const int CURSOR_TITLE_LINE = 1;
	const int CURSOR_RESOURCES_LINE = 2;
	const int CURSOR_MODULES_LINE = 3;
	const int CURSOR_OUTPUT_LINE = 26;
	const int CURSOR_ACTION_LINE = 29; // Line for the action input--always move here after action is performed
	const int CURSOR_OUTPUT_COLS = 120; // Number of columns for the output area

	// Character to display for action progress
	const char* actionProgressChar = "#";

	// Cursor position and color management
	void moveCursor(int row, int col);
	void hideCursor();
	void showCursor();
	std::string getColorCode(int colorNum);
	std::string resetColor();

	// Split string by delimiter
	std::vector<std::string> splitString(const std::string & str, char delimiter = ',') {
		std::istringstream iss(str);
		std::string s;
		std::vector<std::string> result;

		while (std::getline(iss, s, delimiter)) {
			result.push_back(s);
		}
		return result;
	}

	ConfigLoader config;
};
