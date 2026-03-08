#include <string>
#include <filesystem>
#include <vector>
#include <fstream>
#include <sstream>

#include "Other.h"
#include "Menu.h"



Menu::Menu() {this->scoresFolderPath = std::filesystem::current_path() / "Scores"; this->selectedOption = MenuOption::NONE;}

MenuOption Menu::GetSelectedOption() const { return this->selectedOption; }

bool Menu::ScoresFileExist() { return std::filesystem::exists(scoresFolderPath) && std::filesystem::is_directory(scoresFolderPath); }

std::filesystem::path Menu::GetScoresFolderPath() { return this->scoresFolderPath; }

void Menu::UpdateMenu(int selectedIndex) {
	switch (selectedIndex)
	{
	case 0:
		this->selectedOption = MenuOption::START_EASY;
		break;
	case 1:
		this->selectedOption = MenuOption::START_HARD;
		break;
	case 2:
		this->selectedOption = MenuOption::SHOW_SCORES;
		break;
	case 3:
		this->selectedOption = MenuOption::EXIT;
		break;

	default:
		this->selectedOption = MenuOption::NONE;
		break;
	}

}

