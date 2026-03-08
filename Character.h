#pragma once

#include <chrono>
#include "Other.h"
#include "Map.h"



class Character {
private:
    size_t xPosition = 0;
    size_t yPosition = 0;
    float speed = 1.0f;
    Direction whereGo = Direction::NONED;
    float lastMoveTime = 0.0f;
    float moveProgress = 1.0f;

    float renderX = 0.0f;
    float renderY = 0.0f;
    float targetX = 0.0f;
    float targetY = 0.0f;

public:
    Character(void);
    Character(float GivenSpeed);
    Character(size_t GivenX, size_t GivenY);
    Character(size_t GivenX, size_t GivenY, float GivenSpeed);
    virtual ~Character() = default;
    void ChangeDirection(Direction NewWhere);
    void UpdatePos(void);
    void ResetPosition(void);
    void SetPosition(size_t x, size_t y);
    void SetSpeed(float GivenSpeed);
    size_t GetXPosition() const;
    size_t GetYPosition() const;
    float GetSpeed() const;
    Direction GetDirection() const;

    float GetRenderX() const;
    float GetRenderY() const;
    float GetTargetX() const;
    float GetTargetY() const;

    void SetRenderX(float givenX);
    void SetRenderY(float givenY);
    void SetTargetX(float givenX);
    void SetTargetY(float givenY);

    virtual void HandleSpecialBehavior(Map* map, unsigned int& score, GameState& state) = 0;
};