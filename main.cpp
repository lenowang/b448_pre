#include <iostream>
#include <sstream>

#ifdef _WIN32
#include <windows.h> // For Windows console control
#endif

#include "upgradeship.h"
#include "renderer.h"

// Enable ANSI escape codes on Windows
void enableANSI() {
#ifdef _WIN32
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    GetConsoleMode(hConsole, &mode);
    SetConsoleMode(hConsole, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
    // ANSI codes should be enabled by default on mac and linux systems
}

// Simple space mining game with ship upgrades
int main() {

	// Load configuration
    ConfigLoader config;
    config.load();
    UpgradeShip ship;
	ship.setConfig(config);
	Renderer renderer;
	renderer.setConfig(config);

	// Start the game
    std::cout << "Welcome to Space Miner! Type 'help' for commands." << std::endl;

	// Main game loop
    bool running = true;
    while (running) {
		// If ship is destroyed, end the game
        if (ship.isDestroyed()) {
            std::cout << "Your ship has been destroyed! Game over." << std::endl;
            running = false;
            continue;
		}

		// Display the ship with ASCII art
		renderer.render(ship);
        
		// Request player action
        std::cout << "Action: ";
        std::string cmd;
        std::getline(std::cin, cmd);


        // Process player action

		// Split command into action and parameters
        std::string action;
        std::string param;
        if (cmd.empty()) {
            std::cout << "No command entered." << std::endl;
            continue;
		}
        else {
			//split command into action and parameters
			if (cmd.find(' ') != std::string::npos) {
                action = cmd.substr(0, cmd.find(' '));
                param = cmd.substr(cmd.find(' ') + 1);
            }
            else {
                action = cmd;
                param = "";
            }
        }
        
        // Check if player is a quiter
        if (action == "quit" || action == "exit") {
            std::cout << "Exiting game..." << std::endl;
            running = false;
            continue;
		}

		// Call ship action method with parameters
		// NEW: real-time actions run until completed with draw updates
        UpgradeShip::ActionResult actionResult = ship.action(action, param);

        if (!actionResult.success) {
            renderer.render(ship);
            continue;
		}
        else {
            while (true) {
                UpgradeShip::ActionState actionState = ship.update(); // Update ship state in real-time
                renderer.render(ship);

                if (actionState == UpgradeShip::FINISHED) {
                    break;
                }
                else {
                    // Action is still in progress, draw and wait
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                    continue;
                }
            }
        }
    }

	// Wait for player to exit
	std::cout << "Press Enter to exit..." << std::endl;
	std::cin.get(); // Wait for Enter key

    return 0;
}