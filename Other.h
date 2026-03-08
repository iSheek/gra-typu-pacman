#pragma once
#include <string>
#include "raylib.h"


#define MAPSIZE 32

#define SCREENWIDTH 800
#define SCREENHEIGHT 600

#define TILESIZE 16

// 1 - green 2 - orange 3 - purple 4 - red

#define WALLTILE '#' 

#define GREENGHOSTTILE '1'
#define ORANGEGHOSTTILE '2'
#define PURPLEGHOSTTILE '3'
#define REDGHOSTTILE '4'

#define PACMANTILE '@'

#define COINTILE '.'
#define EMPTYTILE '*'
#define GHOSTHOUSEEXITTILE '$'
#define POWERPELLETTILE 'p'


#define HARDMODETIMELIMIT 300.0f



enum GameState { MENU, GAMEPLAY, SCORES, GAME_OVER, GAME_EXIT, WIN, PAUSE };

enum Direction { NONED, UP, DOWN, LEFT, RIGHT };

enum MenuOption {
	START_EASY = 0,
	START_HARD = 1,
	SHOW_SCORES = 2,
	EXIT = 3,
	NONE = 4
};

struct ScoreEntry {
	std::string nickname;
	int score;
	int time;
	bool operator<(const ScoreEntry& other) const {
		if (score != other.score) return score > other.score;
		if (time != other.time) return time < other.time;
		return nickname < other.nickname;
	}
};

struct Move {
	Direction dir;
	size_t nextX, nextY;
	float distance;
};


struct RenderData {
	float ghostX, ghostY;
	Direction ghostDirection;
	Texture2D ghostTexture;
	Rectangle source;
	Rectangle dest;
	Vector2 origin;
};
