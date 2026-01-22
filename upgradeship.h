#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include "utils/configloader.h"
#include <thread>
#include <chrono>

class UpgradeShip {
public:

	// Types
	enum ModuleType {
		FURNACE, // Basic furnace for smelting ores
		PROCESSOR, // Processes other minerals sand, quartz, stone
		EXTRACTOR, // Extracts minerals from the environment
		DISTRIBUTOR, // Allows for storage and sale of resources
		ASSEMBLER, // Assembles items from raw materials
		ENGINE, // Required to travel to new locations
		MACHINE_GUN, // Required for defense in dangerous locaions
		CANNON, // Required for defense against priates
		SHIELD, // Provides overal protection against attacks
		ARMOR, // Provides directional protection against attacks
		COUNT
	};
	struct Module {
		ModuleType type = COUNT;
		int level = 0; // Level of the module, 0 means no module installed
	};
	struct IDPoint {
		int idx = 0; // Index in the grid
		int idy = 0; 
	};
	const int MODULE_GRID_SIZE = 5;

	// For display on actions and results
	struct ActionResult {
		bool success = false;
		std::string message = "TUTORIAL: Add an extractor with 'add extractor' and mine with 'mine' to collect ore.";
		bool isRealTimeAction = false;
	};

	enum ActionState {
		FINISHED, MINING, PROCESSING, DISTRIBUTING, ASSEMBLING, RELOCATING
	};
	const int ACTION_STEPS = 1; // Max progress for an action
	const int ACTION_PROGRESS_STEPS = 60; // Max progress for an action


	// Constructor
	UpgradeShip() {
		// Add default modules
		modules.assign(MODULE_GRID_SIZE, std::vector<Module>(MODULE_GRID_SIZE)); // Initialize the 2D grid with empty modules
		modules[MODULE_GRID_SIZE / 2][MODULE_GRID_SIZE / 2] = { FURNACE, 1 }; // Furnace in the center
		modules[MODULE_GRID_SIZE / 2 + 1][MODULE_GRID_SIZE / 2] = { PROCESSOR, 1 }; // Processor above to the furnace
		initSkills();
	}


	// Basic module management------------------------------------------------
	void addModule(ModuleType type, int level, int idx=-1, int idy=-1) {
		if (idx < 0 || idx >= modules.size() || idy < 0 || idy >= modules[0].size()) {
			return;
		}
		if (modules[idx][idy].level > 0) {
			return;
		}
		if (type < 0 || type >= COUNT) {
			return;
		}
		modules[idx][idy] = { type, level };
	}
	bool removeModule(int idx = -1, int idy = -1) {
		if (idx < 0 || idx >= modules.size() || idy < 0 || idy >= modules[0].size()) {
			return false;
		}
		modules[idx][idy] = { FURNACE, 0 }; // Reset the module to default (no module)
		return true;
	}
	bool upgradeModule(int idx = -1, int idy = -1) {
		if (idx < 0 || idx >= modules.size() || idy < 0 || idy >= modules[0].size()) {
			return false;
		}
		modules[idx][idy].level++;
		return true;
	}


	// ID management-----------------------------------------------------
	IDPoint parseModuleID(std::string param) {
		// Modules IDs in the form A1, where and A is column 1 is the row number
		if (param.length() != 2) {
			return IDPoint{ -1, -1 }; // Invalid ID
		}
		// Splite param into row and column
		int row = param[0];
		try {
			row = std::stoi(param.substr(1)); // Convert to zero-based index
		}
		catch (const std::invalid_argument&) {
			return IDPoint{ -1, -1 }; // Invalid ID
		}
		char column = toupper(param[0]);
		if (column < 'A' || column > 'Z') {
			return IDPoint{ -1, -1 }; // Invalid ID
		}
		int col = column - 'A'; // Convert to zero-based index

		// Check if the indices are within bounds
		if (col < 0 || col >= MODULE_GRID_SIZE || row < 1 || row > MODULE_GRID_SIZE) {
			return IDPoint{ -1, -1 }; // Invalid ID
		}

		return IDPoint{ col, row };
	}
	char getIDChar(int idx) const {
		return 'A' + idx; // Convert index to a character (A, B, C, ...)
	}
	std::string getIDString(IDPoint loc) const {
		return std::string(1, getIDChar(loc.idx)) + std::to_string(loc.idy); // Convert to A1, B2, etc.
	}


	// Player API-------------------------------------------------------------
	bool playerAddModule(ModuleType type, int idx = -1, int idy = -1);
	void getNextFreeSlot(int& idx, int& idy) const;

	// Real-time updates-----------------------------------------------------
	// Takes an action string and performs the corresponding action on the ship
	// Returns if action was successful or not
	UpgradeShip::ActionResult action(const std::string& action, const std::string& param);
	ActionState update();


	// Setters----------------------------------------------------------------
	void setConfig(const ConfigLoader& configLoader) {
		config = configLoader;
		resources["cash"] = config["start_cash"];
		resources["ore"] = config["start_ore"];
		resources["metal"] = config["start_metal"];
	}


	// Getters----------------------------------------------------------------
	// Modules
	const std::vector<std::vector<Module>>& getModules() const { return modules; }
	const Module& getModule(int idx, int idy) const { 
		return modules[idx][idy];
	}
	int getLevel(ModuleType t);


	// Types
	std::string getModuleName(ModuleType t) const;
	ModuleType getModuleType(const std::string& name);


	// General
	bool isDestroyed() const { return isDestoryed; }
	bool isFirstMine() const { return firstMine; }
	ActionState getActionState() const { return currentActionState; }
	int getActionProgress() const { return actionProgress; }
	const std::unordered_map<std::string, float>& getResources() const { return resources; }
	int getLocationResourceCount() const { return locationResourceCount; }
	ActionResult getActionResult() const { return result; }
	std::string getSkillPathName() const;
	int getUnlockedSkillCount() const { return (int)unlockedSkills.size(); }

	

private:
	struct SkillDef {
		std::string id;
		std::string name;
		int branch = 0;
		float costCash = 0.0f;
		std::vector<std::string> prerequisites;
	};

	bool firstMine = true;
	bool isDestoryed = false; // Flag to indicate if the ship is destroyed
	ConfigLoader config;
	std::vector<std::vector<Module>> modules; // position in grid represents the module slot for player access
	std::unordered_map<std::string, float> resources; // Resources available on the ship, e.g. ores, minerals, etc.
	std::unordered_map<std::string, SkillDef> skillDefs;
	std::vector<std::string> industrySkillOrder;
	std::vector<std::string> militarySkillOrder;
	std::unordered_set<std::string> unlockedSkills;
	int selectedSkillBranch = 0;
	float miningYieldMultiplier = 1.0f;
	float processingEfficiencyMultiplier = 1.0f;
	float sellPriceMultiplier = 1.0f;
	int defenseBonus = 0;
	int pirateAttackChancePct = 10;

	// String conversion helper
	int strToInt(const std::string& str) const {
		try {
			return std::stoi(str);
		} catch (const std::invalid_argument&) {
			return -1; // Default value if conversion fails
		}
	}

	void initSkills();
	ActionResult handleSkillsCommand();
	ActionResult handleUnlockSkillCommand(const std::string& skillIdRaw);
	void applySkillEffects(const std::string& skillId);
	std::string normalizeSkillId(const std::string& skillIdRaw) const;
	

	// For testing different locations and depleting resources
	// NOTE: Should eventually be a different structure
	int locationResourceCount = 200;

	// For real-time updates
	ActionState currentActionState = FINISHED; // Current action state
	int actionProgress = 0; // Progress of the current action
	ActionResult result;
	std::string addModResult = "";
};
