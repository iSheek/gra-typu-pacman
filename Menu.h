#pragma once

#include <string>
#include <filesystem>
#include <vector>



class Menu {
private:
	MenuOption selectedOption = MenuOption::NONE;
	std::filesystem::path scoresFolderPath = std::filesystem::current_path() / "Scores";

public:
	Menu();

	MenuOption GetSelectedOption() const;

	bool ScoresFileExist();

	std::filesystem::path GetScoresFolderPath();

	void UpdateMenu(int selectedIndex);


};