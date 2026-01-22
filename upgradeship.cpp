#include <iostream>
#include <algorithm>
#include <cctype>
#include <sstream>
#include "upgradeship.h"

void UpgradeShip::initSkills() {
    skillDefs.clear();
    industrySkillOrder.clear();
    militarySkillOrder.clear();
    unlockedSkills.clear();
    selectedSkillBranch = 0;
    miningYieldMultiplier = 1.0f;
    processingEfficiencyMultiplier = 1.0f;
    sellPriceMultiplier = 1.0f;
    defenseBonus = 0;
    pirateAttackChancePct = 10;

    {
        SkillDef def;
        def.id = "efficient_mining";
        def.name = "Efficient Mining";
        def.branch = 1;
        def.costCash = 300.0f;
        skillDefs[def.id] = def;
        industrySkillOrder.push_back(def.id);
    }
    {
        SkillDef def;
        def.id = "refining";
        def.name = "Refining";
        def.branch = 1;
        def.costCash = 500.0f;
        def.prerequisites = { "efficient_mining" };
        skillDefs[def.id] = def;
        industrySkillOrder.push_back(def.id);
    }
    {
        SkillDef def;
        def.id = "market";
        def.name = "Market";
        def.branch = 1;
        def.costCash = 800.0f;
        def.prerequisites = { "refining" };
        skillDefs[def.id] = def;
        industrySkillOrder.push_back(def.id);
    }

    {
        SkillDef def;
        def.id = "reinforced_hull";
        def.name = "Reinforced Hull";
        def.branch = 2;
        def.costCash = 300.0f;
        skillDefs[def.id] = def;
        militarySkillOrder.push_back(def.id);
    }
    {
        SkillDef def;
        def.id = "tactical_systems";
        def.name = "Tactical Systems";
        def.branch = 2;
        def.costCash = 500.0f;
        def.prerequisites = { "reinforced_hull" };
        skillDefs[def.id] = def;
        militarySkillOrder.push_back(def.id);
    }
    {
        SkillDef def;
        def.id = "warp_navigation";
        def.name = "Warp Navigation";
        def.branch = 2;
        def.costCash = 800.0f;
        def.prerequisites = { "tactical_systems" };
        skillDefs[def.id] = def;
        militarySkillOrder.push_back(def.id);
    }
}

std::string UpgradeShip::getSkillPathName() const {
    if (selectedSkillBranch == 1) return "industry";
    if (selectedSkillBranch == 2) return "military";
    return "none";
}

std::string UpgradeShip::normalizeSkillId(const std::string& skillIdRaw) const {
    std::string s = skillIdRaw;
    auto notSpace = [](int ch) { return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}

void UpgradeShip::applySkillEffects(const std::string& skillId) {
    if (skillId == "efficient_mining") {
        miningYieldMultiplier = 1.25f;
    }
    else if (skillId == "refining") {
        processingEfficiencyMultiplier = 1.25f;
    }
    else if (skillId == "market") {
        sellPriceMultiplier = 1.25f;
    }
    else if (skillId == "reinforced_hull") {
        defenseBonus += 2;
    }
    else if (skillId == "tactical_systems") {
        defenseBonus += 2;
    }
    else if (skillId == "warp_navigation") {
        pirateAttackChancePct = 3;
    }
}

UpgradeShip::ActionResult UpgradeShip::handleSkillsCommand() {
    ActionResult r;
    r.success = true;

    auto statusFor = [&](const SkillDef& def) -> std::string {
        if (unlockedSkills.count(def.id) > 0) return "UNLOCKED";
        if (selectedSkillBranch != 0 && selectedSkillBranch != def.branch) return "BLOCKED";
        for (const auto& pre : def.prerequisites) {
            if (unlockedSkills.count(pre) == 0) return "LOCKED";
        }
        return "AVAILABLE";
    };

    std::ostringstream ss;
    ss << "Skill Trees\n";
    ss << "Chosen path: " << getSkillPathName() << "\n";
    ss << "Use: unlock <skill_id>\n\n";

    ss << "Industry:\n";
    for (const auto& id : industrySkillOrder) {
        const auto& def = skillDefs.at(id);
        ss << " [" << statusFor(def) << "] " << def.id << " - " << def.name << " (cost: " << (int)def.costCash << " cash)\n";
    }
    ss << "\nMilitary:\n";
    for (const auto& id : militarySkillOrder) {
        const auto& def = skillDefs.at(id);
        ss << " [" << statusFor(def) << "] " << def.id << " - " << def.name << " (cost: " << (int)def.costCash << " cash)\n";
    }

    r.message = ss.str();
    return r;
}

UpgradeShip::ActionResult UpgradeShip::handleUnlockSkillCommand(const std::string& skillIdRaw) {
    ActionResult r;
    const std::string skillId = normalizeSkillId(skillIdRaw);
    if (skillId.empty()) {
        r.message = "FAULT: Missing skill id. Use: unlock <skill_id>";
        return r;
    }

    auto it = skillDefs.find(skillId);
    if (it == skillDefs.end()) {
        r.message = "FAULT: Unknown skill: " + skillId;
        return r;
    }
    const SkillDef& def = it->second;

    if (unlockedSkills.count(def.id) > 0) {
        r.message = "Unlocked already: " + def.id;
        r.success = true;
        return r;
    }

    if (selectedSkillBranch != 0 && selectedSkillBranch != def.branch) {
        r.message = "FAULT: Skill path already chosen: " + getSkillPathName() + ". This skill is blocked.";
        return r;
    }

    std::vector<std::string> missing;
    for (const auto& pre : def.prerequisites) {
        if (unlockedSkills.count(pre) == 0) missing.push_back(pre);
    }
    if (!missing.empty()) {
        std::ostringstream ss;
        ss << "FAULT: Missing prerequisites: ";
        for (size_t i = 0; i < missing.size(); ++i) {
            ss << missing[i];
            if (i + 1 < missing.size()) ss << ", ";
        }
        r.message = ss.str();
        return r;
    }

    if (resources["cash"] < def.costCash) {
        r.message = "FAULT: Not enough cash to unlock " + def.id + ".";
        return r;
    }

    resources["cash"] -= def.costCash;
    unlockedSkills.insert(def.id);
    if (selectedSkillBranch == 0) selectedSkillBranch = def.branch;
    applySkillEffects(def.id);

    r.success = true;
    r.message = "Unlocked " + def.id + " - " + def.name + " for " + std::to_string((int)def.costCash) + " cash.";
    return r;
}

// Player API
UpgradeShip::ActionResult UpgradeShip::action(const std::string& action, const std::string& param) {
	// Initialize result to be outputed by the rendered
	result = ActionResult();
    if (firstMine) {
        result.message = "TUTORIAL: Add an extractor with 'add extractor' and mine with 'mine' to collect ore.\n";
    }
    else {
        result.message = "";
    }

    if (action == "skills") {
        result = handleSkillsCommand();
        return result;
    }
    else if (action == "unlock") {
        result = handleUnlockSkillCommand(param);
        return result;
    }

    // Mine
    if (action == "mine") {
        if (locationResourceCount <= 0) {
            result.message += "FAULT: No resources left to mine at this location.";
            return result;
        }

        int level = getLevel(EXTRACTOR);
        if (level > 0) {
            float yield = level * config["mining_yield"] * miningYieldMultiplier;
            resources["ore"] += yield;
            locationResourceCount -= yield;
            
            result.success = true;
            result.isRealTimeAction = true;
            currentActionState = MINING;

            if (firstMine) {
                result.message = "TUTORIAL: You mined ore! Now 'process' it into metal to 'sell' for cash or use to 'upgrade' modules.\n";
                firstMine = false;
            }
            result.message += "Mining " + std::to_string(yield) + " ore.";
        }
        else {
            result.message += "FAULT: Need extractor to mine.";
        }
        return result;
    }

    // Process
    else if (action == "process") {
        int processingLevel = getLevel(PROCESSOR);
        if (processingLevel > 0 && resources["ore"] > 0) {
            float metal = resources["ore"] * processingLevel * config["processing_efficiency"] * processingEfficiencyMultiplier;
            resources["metal"] += metal;
            resources["ore"] = 0;
            result.message += "Processing " + std::to_string(metal) + " metal.";
            result.success = true;
            result.isRealTimeAction = true;
            currentActionState = PROCESSING;
        }
        else {
            result.message += "FAULT: Needed: processor and ore to process.";
        }
        return result;
    }

    // Sell metal
    else if (action == "sell") {
        // Check if there is a distributor and enough metal
        int level = getLevel(UpgradeShip::DISTRIBUTOR);
        if (level > 0 && resources["metal"] > 0) {
            float cash_gained = resources["metal"] * config["sell_price"] * sellPriceMultiplier;
            resources["cash"] += cash_gained;
            resources["metal"] = 0;
            result.message += "Selling metal for " + std::to_string(cash_gained) + " cash.";
            result.success = true;
            result.isRealTimeAction = true;

            currentActionState = DISTRIBUTING; // Set current action state to mining -- to then be updated in update()
        }
        else {
            result.message += "FAULT: Needed: distributor and metal to sell.";
        }
        return result;
    }

    // Upgrade module
    else if (action == "upgrade") {
        // Check if we have a furnace and enough metal
        if (getLevel(UpgradeShip::FURNACE) == 0) {
            result.message += "FAULT: Need furnace to upgrade modules.";
            return result;
        }
        if (resources["metal"] < config["upgrade_base"]) {
            result.message += "FAULT: Not enough metal to upgrade modules.";
            return result;
        }


        // Parse the module ID
        IDPoint gridLocation = parseModuleID(param);

        if (gridLocation.idx < 0 || gridLocation.idy < 0) {
            result.message += "FAULT: Cannot upgrade, invalid module ID: " + param;
        }

        upgradeModule(gridLocation.idx, gridLocation.idy);
        result.success = true;
        return result;
    }

    // Assumble module (using metal)
    else if (action == "assemble") {
        std::string modType = param.substr(0, param.find(' '));
        ModuleType type = getModuleType(modType);

        // Check the player has an assembler
        if (getLevel(UpgradeShip::ASSEMBLER) == 0) {
            result.message += "FAULT: Need assembler to assemble modules.";
            return result;;
        }
        // Check for a valid module type
        if (type == COUNT) {
            result.message += "FAULT: Unknown module type: '" + param + "'";
            return result;
        }

        // Check the player has enough metal to assemble the module
        float cost = config["module_cost_" + param] * config["module_discount_metal"];
        if (resources["metal"] < cost) {
            result.message += "FAULT: Not enough metal to assemble " + param + ".";
            return result;
        }

        // Parse the module ID (if provided)
        std::string id = "";
        if (param.find(' ') != std::string::npos) {
            id = param.substr(param.find(' ') + 1, param.length());
        }

        // Check if ID is valid
        IDPoint gridLocation = parseModuleID(id);
        if (id.length() > 0 && (gridLocation.idx == -1 || gridLocation.idy == -1)) {
            result.message += "FAULT: Cannot buy, invalid module ID: " + id;
            return result;
        }

        // Assemble the module if ID is valid (will be placed in first available location if not provided)
        if (playerAddModule(type, gridLocation.idx, gridLocation.idy)) {
            result.message += addModResult  + " with " + std::to_string(cost) + " metal.";
            result.success = true;
            resources["metal"] -= cost;

            currentActionState = ASSEMBLING; // Set current action state to mining -- to then be updated in update()
        }
        else {
            result.message += addModResult;
        }
        return result;
    }

    // Relocate ship (for now, just to a random location)
    else if (action == "relocate") {
        // Check if we have an engine
        if (getLevel(UpgradeShip::ENGINE) == 0) {
            result.message += "FAULT: Needed: engine to relocate.";
            return result;
        }

        // Random priate attack chance
        if (rand() % 100 < pirateAttackChancePct) {

            result.message += "Pirate attack! Defend your ship!";

            // Get defence module levels
            int totalDefence = 0;
            for (int i = 0; i < modules.size(); ++i) {
                for (int j = 0; j < modules[i].size(); ++j) {
                    Module& m = modules[i][j];
                    if (m.type == SHIELD || m.type == ARMOR || m.type == UpgradeShip::MACHINE_GUN || m.type == UpgradeShip::CANNON) {
                        totalDefence += m.level;
                    }
                }
            }
            totalDefence += defenseBonus;

            int attack = rand() % 4;
            if (totalDefence > attack) {
                result.message += "Pirates attacked, but your ship defended with " + std::to_string(totalDefence) + " defence!";
                result.message += "You successfully defended against the pirate attack!";
            }
            else {
                result.message += "Your ship was destroyed by the pirates!";
                isDestoryed = true;
                return result;
            }
        }

        // Relocate ship to a new location (for now, just reset resources)
        locationResourceCount = 1000; // Reset resources after relocation

        result.message += "Ship relocating to a new location.";
        result.success = true;

        currentActionState = RELOCATING; // Set current action state to mining -- to then be updated in update()

        return result;
    }

    // Buy module
    else if (action == "add") {
        std::string modType = param.substr(0, param.find(' '));
        ModuleType type = getModuleType(modType);

        // Check for valid module type
        if (type == COUNT) {
            result.message += "FAULT: Unknown module type: '" + modType + "'";
            return result;
        }

        // Check if the player has enough cash
        float cost = config["module_cost_" + modType];
        if (resources["cash"] < cost) {
            result.message += "FAULT: Not enough cash to buy " + modType + ".";
            return result;
        }

        // Parse the module ID (if provided)
        std::string id = "";
        if (param.find(' ') != std::string::npos) {
            id = param.substr(param.find(' ') + 1, param.length());
        }

        // Check if ID is valid
        IDPoint gridLocation = parseModuleID(id);
        if (id.length() > 0 && (gridLocation.idx == -1 || gridLocation.idy == -1)) {
            result.message += "FAULT: Cannot buy, invalid module ID: " + id;
            return result;
        }

        // Assemble the module if ID is valid or not provided (will be placed in first available location if not ID provided)
        if (playerAddModule(type, gridLocation.idx, gridLocation.idy)) {
            result.message += addModResult + " with " + std::to_string(cost) + " cash.";
            result.success = true;
            resources["cash"] -= cost;
        }
        else {
            result.message += addModResult;
        }
        return result;
    }

    // Remove module
    else if (action == "remove") {
        IDPoint gridLocation = parseModuleID(param);
        if (!removeModule(gridLocation.idx, gridLocation.idy)) {
            result.message += "FAULT: Cannot remove module, invalid ID: " + param;
        }
        else {
            result.message += "Removed module with ID: " + getIDString(gridLocation);
            result.success = true;
        }
        return result;
    }

    // Help command
    else if (action == "help") {
        result.message = "Available actions: ";
        if (getLevel(EXTRACTOR) > 0) result.message += "mine, ";
        if (getLevel(PROCESSOR) > 0) result.message += "process, ";
        if (getLevel(DISTRIBUTOR) > 0) result.message += "sell, ";
        if (getLevel(ASSEMBLER) > 0) result.message += "assemble <mod_type> <optional_mod_id>, ";
        if (getLevel(FURNACE) > 0) result.message += "upgrade <mod_id>, ";
        if (getLevel(ENGINE) > 0) result.message += "relocate, ";
        result.message += "skills, unlock <skill_id>, add <mod_type> <optional_mod_id>, remove <mod id>, quit\n";

        result.message += "Module types: furnace, processor, extractor, distributor, assembler, engine, machine_gun, cannon, shield, armor";
        result.success = true;
        return result;
    }

    // Invalid action
    else {
        result.message += "Invalid action or parameters.";
        return result;
    }
}

// Updates the action state of the ship if an action is in progress
UpgradeShip::ActionState UpgradeShip::update() {
	// Update the action state based on the current action
    if (currentActionState != FINISHED) {
		actionProgress += ACTION_STEPS; // Increment action progress
        if (actionProgress >= ACTION_PROGRESS_STEPS) {
            // Action is finished
            currentActionState = FINISHED;
            actionProgress = 0; // Reset action progress
        }
    }
    return currentActionState;
}

bool UpgradeShip::playerAddModule(ModuleType type, int idx, int idy) {
    if (idx < 0 || idx >= modules.size() || idy < 0 || idy >= modules[0].size()) {
        // If no specific position is given, find the first empty slot next to another module
        getNextFreeSlot(idx, idy);
        if (idx == -1 || idy == -1) {
            addModResult = "No free slot found, cannot add module.";
            return false;
        }
    }
    if (modules[idx][idy].level > 0) {
        addModResult = "Cannot add module to an already occupied slot: " + getIDString({ idx, idy });
        return false;

    }
    if (type < 0 || type >= COUNT) {
        addModResult = "Invalid module type: " + getModuleName(type);
        return false;
    }

    addModule(type, 1, idx, idy); // Default level is 1 for player added modules
    addModResult = "Module added at position: " + getIDString({ idx, idy });
    return true;
}

void UpgradeShip::getNextFreeSlot(int& idx, int& idy) const {
    for (int i = 0; i < modules.size(); ++i) {
        for (int j = 0; j < modules[i].size(); ++j) {
            if (modules[i][j].level > 0) {
                // Check adjacent positions for an empty slot
                for (int dx = -1; dx <= 1; ++dx) {
                    for (int dy = -1; dy <= 1; ++dy) {
                        if (dx == 0 && dy == 0) continue; // Skip the same position
                        int newX = i + dx;
                        int newY = j + dy;
                        if (newX >= 0 && newX < modules.size() && newY >= 0 && newY < modules[0].size() && modules[newX][newY].level == 0) {
                            idx = newX;
                            idy = newY;
                            break;
                        }
                    }
                    if (idx != -1 && idy != -1) break; // Exit if found a position
                }
            }
        }
    }
}

std::string UpgradeShip::getModuleName(ModuleType t) const {
    switch (t) {
    case FURNACE: return "furnace";
    case PROCESSOR: return "processor";
    case EXTRACTOR: return "extractor";
    case DISTRIBUTOR: return "distributor";
    case ASSEMBLER: return "assembler";
    case ENGINE: return "engine";
    case MACHINE_GUN: return "machine_gun";
    case CANNON: return "cannon";
    case SHIELD: return "shield";
    case ARMOR: return "armor";
    default: return "unknown";
    }
}

UpgradeShip::ModuleType UpgradeShip::getModuleType(const std::string& name) {
    if (name == "furnace") return FURNACE;
    else if (name == "processor") return PROCESSOR;
    else if (name == "extractor") return EXTRACTOR;
    else if (name == "distributor") return DISTRIBUTOR;
    else if (name == "assembler") return ASSEMBLER;
    else if (name == "engine") return ENGINE;
    else if (name == "machine_gun") return MACHINE_GUN;
    else if (name == "cannon") return CANNON;
    else if (name == "shield") return SHIELD;
    else if (name == "armor") return ARMOR;
    else return COUNT;
}

int UpgradeShip::getLevel(ModuleType t) {
    int level = 0;
    for (int i = 0; i < modules.size(); ++i) {
        for (int j = 0; j < modules[i].size(); ++j) {
            Module& m = modules[i][j];
            if (m.type == t) level += m.level;
        }
    }
    return level;
}
