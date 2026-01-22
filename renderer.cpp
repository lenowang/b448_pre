#include <iostream>
#include <sstream>
#include "renderer.h"

// Output to the command line display for the UpgradeShip game
void Renderer::render(const UpgradeShip& ship) {
    // Clear the output lines
    hideCursor();
    moveCursor(CURSOR_TITLE_LINE, 0);
    for (int i = 0; i < CURSOR_MODULES_LINE; ++i) {
        std::cout << std::string(CURSOR_OUTPUT_COLS, ' ') << std::endl;
    }
    moveCursor(CURSOR_TITLE_LINE, 0);
    std::cout << "WELCOME TO SPACE MINER! Type 'help' for commands." << std::endl;

    // Print resources
    moveCursor(CURSOR_RESOURCES_LINE, 0);
    printResources(ship);

    // Print ship modules
    moveCursor(CURSOR_MODULES_LINE, 0);
    printShip(ship);

    // Output
    hideCursor();
    moveCursor(CURSOR_OUTPUT_LINE, 0);
    std::cout << std::string(CURSOR_OUTPUT_COLS, ' ') << std::endl;
    std::cout << std::string(CURSOR_OUTPUT_COLS, ' ') << std::endl;
    //std::cout << std::string(CURSOR_OUTPUT_COLS, ' ') << std::endl;
    moveCursor(CURSOR_OUTPUT_LINE, 0);
    std::cout << ship.getActionResult().message;

    // Show cursor again
    moveCursor(CURSOR_ACTION_LINE, 0);
    std::cout << std::string(CURSOR_OUTPUT_COLS, ' ');
    moveCursor(CURSOR_ACTION_LINE, 0);
    if (ship.getActionState() == UpgradeShip::FINISHED) {
        showCursor();
    }
    else {
        // Show loading animation
        int actionProgress = ship.getActionProgress();
        std::cout << "Action Progress: [" << std::string(actionProgress, *actionProgressChar) << std::string(ship.ACTION_PROGRESS_STEPS - actionProgress, '-') << "] " << (actionProgress * 100 / ship.ACTION_PROGRESS_STEPS) << "%";
    }
}

// Print ship modules in a grid format with ASCII art
void Renderer::printShip(const UpgradeShip& ship) {
    auto& modules = ship.getModules();
    // Get ASCII art for each module type
    std::vector<std::vector<std::string>> moduleStrings;
    moduleStrings.resize(modules.size());
    for (int i = 0; i < moduleStrings.size(); ++i) {
        moduleStrings[i].resize(modules[i].size());
    }
    for (int i = 0; i < modules.size(); ++i) {
        for (int j = 0; j < modules[i].size(); ++j) {
            moduleStrings[i][j] = printShipHelper(ship, modules[i][j].type, i, j);
        }
    }

    // Split ASCII art into rows
    std::vector<std::vector<std::vector<std::string>>> moduleStringsSplit;
    moduleStringsSplit.resize(modules.size());
    for (int i = 0; i < moduleStrings.size(); ++i) {
        moduleStringsSplit[i].resize(modules[i].size());
    }
    for (int i = 0; i < modules.size(); ++i) {
        for (int j = 0; j < modules[i].size(); ++j) {
            std::vector<std::string> splitRow = splitString(moduleStrings[i][j], '\n');
            moduleStringsSplit[i][j] = splitRow;
        }
    }

    // Print the ship modules in a grid format
    std::cout << "\nShip Modules=============================" << std::endl;
    for (int row = 0; row < moduleStringsSplit.size(); ++row) {
        for (int line = 0; line < moduleStringsSplit[row][0].size(); ++line) {
            for (int col = 0; col < moduleStringsSplit[row].size(); ++col) {
                if (line < moduleStringsSplit[row][col].size()) {
                    std::cout << moduleStringsSplit[row][col][line] << " ";
                }
                else {
                    std::cout << "          "; // Empty space for missing lines
                }
            }
            std::cout << std::endl;
        }
    }
    std::cout << "=========================================\n";
}

// Print ship helper to visualize the modules and their levels
std::string Renderer::printShipHelper(const UpgradeShip& ship, UpgradeShip::ModuleType type, int idx, int idy) {
	auto& modules = ship.getModules();
    std::string module;
    std::string colorCode = getColorCode(config["color_empty"]);

    if (type != UpgradeShip::COUNT) {
        colorCode = getColorCode(config["color_" + ship.getModuleName(type)]);
    }

    if (type == UpgradeShip::COUNT) { // Empty module
        module += colorCode + "              " + resetColor() + "\n";
        module += " ID:          \n";
        module += " <EMPTY>      \n";
        module += "              \n";
    }
    else if (type == UpgradeShip::FURNACE) {
        module += colorCode + "_------------_" + resetColor() + "\n";
        module += "|ID:   Lvl:  |\n";
        module += "|            |\n";
        module += "|____________|\n";
    }
    else if (type == UpgradeShip::ENGINE) {
        module += colorCode + "_------------_" + resetColor() + "\n";
        module += "|ID:   Lvl:  |\n";
        module += "|            |\n";
        module += "-@@@@@@@@@@@@-\n";
    }
    else if (type == UpgradeShip::PROCESSOR) {
        module += colorCode + "@------------@" + resetColor() + "\n";
        module += "|ID:   Lvl:  |\n";
        module += "|            |\n";
        module += "--||--||--||--\n";
    }
    else if (type == UpgradeShip::DISTRIBUTOR) {
        module += colorCode + "--||--||--||--" + resetColor() + "\n";
        module += "|ID:   Lvl:  |\n";
        module += "|            |\n";
        module += "--|--------|--\n";
    }
    else {
        module += colorCode + "|------------|" + resetColor() + "\n";
        module += "|ID:   Lvl:  |\n";
        module += "|            |\n";
        module += "|------------|\n";
    }

    // Insert module type name
    if (type != UpgradeShip::COUNT) {
        std::string typeName = ship.getModuleName(type);
        module.replace(module.find("\n", module.find("\n") + 1) + 2, typeName.length(), typeName);
    }

    // Insert module level
    if (type != UpgradeShip::COUNT) {
        std::string levelStr = std::to_string(modules[idx][idy].level); // Assuming the module is at (3, 3)
        module.replace(module.find_last_of(":") + 1, levelStr.length(), levelStr);
    }

    // Insert module ID
    std::string idStr = ship.getIDChar(idx) + std::to_string(idy); // Convert to 1-based index for display
    module.replace(module.find_first_of(":") + 1, idStr.length(), idStr);

	UpgradeShip::ActionState currentActionState = ship.getActionState();
    // If current action is in progress, add a spinner animation
    if (currentActionState != UpgradeShip::FINISHED) {
        bool addLoading = false;
        if (currentActionState == UpgradeShip::MINING && type == UpgradeShip::EXTRACTOR) {
            addLoading = true;
        }
        else if (currentActionState == UpgradeShip::PROCESSING && type == UpgradeShip::PROCESSOR) {
            addLoading = true;
        }
        else if (currentActionState == UpgradeShip::DISTRIBUTING && type == UpgradeShip::DISTRIBUTOR) {
            addLoading = true;
        }
        else if (currentActionState == UpgradeShip::ASSEMBLING && type == UpgradeShip::ASSEMBLER) {
            addLoading = true;
        }
        else if (currentActionState == UpgradeShip::RELOCATING && type == UpgradeShip::ENGINE) {
            addLoading = true;
        }

        if (addLoading) {
            // Add a spinner animation to the module in the four corners
            std::string spinner = "+/-|+/-|+/-|"; // Spinner characters
			int actionProgress = ship.getActionProgress();
            int spinnerIndex = (int)ceil(actionProgress / (ship.ACTION_PROGRESS_STEPS / spinner.length())) % spinner.length();
            char currentChar = spinner[spinnerIndex];

            // Add the spinner characters the module
            for (size_t i = 0; i < module.length(); ++i) {
                if (module[i] == '|') {
                    module[i] = currentChar; // Replace '-' with spinner character
                }
            }
            module[module.find('\n') + 1] = currentChar; // Top-right corner
        }
    }

    return module;
}

// Print resources
void Renderer::printResources(const UpgradeShip& ship) {
	auto resources = ship.getResources();
    std::cout << "Resources: Ore = " << resources["ore"]
        << " Metal = " << resources["metal"]
        << " Cash = " << resources["cash"] << std::endl;
    std::cout << "Skill path: " << ship.getSkillPathName() << " (" << ship.getUnlockedSkillCount() << " unlocked)" << std::endl;
    std::cout << "Location ore unmined: " << ship.getLocationResourceCount() << std::endl;
}


// Command line helper functions---------------------------------------------------
void Renderer::moveCursor(int row, int col) {
    std::cout << "\033[" << row << ";" << col << "H";
}

void Renderer::hideCursor() {
    std::cout << "\033[?25l";
}

void Renderer::showCursor() {
    std::cout << "\033[?25h";
}

std::string Renderer::getColorCode(int colorNum) {
    return "\033[" + std::to_string(colorNum) + "m";
}

std::string Renderer::resetColor() {
    return "\033[0m";
}
