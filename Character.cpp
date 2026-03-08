#include <chrono>
#include <thread>

#include "Other.h"
#include "Character.h"
#include "raylib.h"





	Character::Character() {}
	Character::Character(float GivenSpeed) { this->speed = GivenSpeed; }
	Character::Character(size_t GivenX, size_t GivenY) { this->xPosition = GivenX; this->yPosition = GivenY; }
	Character::Character(size_t GivenX, size_t GivenY, float GivenSpeed) { this->xPosition = GivenX; this->yPosition = GivenY; this->speed = GivenSpeed; }

	void Character::ChangeDirection(Direction NewWhere) { this->whereGo = NewWhere; }

	void Character::UpdatePos() {
		float currentTime = GetTime();
		float moveDuration = (1.0f / this->speed) / 5.0f;
		float deltaTime = currentTime - lastMoveTime;

		if (moveProgress < 1.0f) {
			moveProgress += deltaTime / moveDuration;
			if (moveProgress >= 1.0f) {
				moveProgress = 1.0f;
				xPosition = static_cast<size_t>(targetX / TILESIZE);
				yPosition = static_cast<size_t>(targetY / TILESIZE);
				renderX = targetX;
				renderY = targetY;
			}
			renderX = xPosition * TILESIZE + (targetX - xPosition * TILESIZE) * moveProgress;
			renderY = yPosition * TILESIZE + (targetY - yPosition * TILESIZE) * moveProgress;
			lastMoveTime = currentTime;
			return;
		}

		if (whereGo == Direction::NONED) return;

		size_t nextX = xPosition;
		size_t nextY = yPosition;

		switch (this->whereGo)
		{
		case Direction::UP:
			if (yPosition > 0) nextY--;
			break;
		case Direction::DOWN:
			if (yPosition < MAPSIZE - 1) nextY++;
			break;
		case Direction::LEFT:
			if (xPosition > 0) nextX--;
			break;
		case Direction::RIGHT:
			if (xPosition < MAPSIZE - 1) nextX++;
			break;
		default:
			return;
		}
		targetX = nextX * TILESIZE;
		targetY = nextY * TILESIZE;
		moveProgress = 0.0f;
		lastMoveTime = currentTime;
	}

	void Character::SetSpeed(float GivenSpeed) { this->speed = GivenSpeed; }

	void Character::ResetPosition() {
		this->xPosition = 0;
		this->yPosition = 0;
	}
	void Character::SetPosition(size_t x, size_t y) {
		this->xPosition = x;
		this->yPosition = y;
	}

	size_t Character::GetXPosition() const {
		return this->xPosition;
	}
	size_t Character::GetYPosition() const {
		return this->yPosition;
	}

	float Character::GetSpeed() const { return this->speed; }

	Direction Character::GetDirection() const { return this->whereGo; }

	float Character::GetRenderX() const { return this->renderX; }
	float Character::GetRenderY() const { return this->renderY; }
	float Character::GetTargetX() const { return this->targetX; }
	float Character::GetTargetY() const { return this->targetY; }

	void Character::SetRenderX(float givenX) { this->renderX = givenX; }
	void Character::SetRenderY(float givenY) { this->renderY = givenY; }
	void Character::SetTargetX(float givenX) { this->targetX = givenX; }
	void Character::SetTargetY(float givenY) { this->targetX = givenY; }