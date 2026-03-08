#include "Ghost.h"
#include "Map.h"

Ghost::Ghost() {}
Ghost::Ghost(size_t GivenX, size_t GivenY, float GivenSpeed) : Character(GivenX, GivenY, GivenSpeed) {}

void Ghost::SetNextWantedDirection(Direction where) { this->nextWantedDirection = where; }
Direction Ghost::GetNextWantedDirection() const { return this->nextWantedDirection; }

void Ghost::UpdateDirectionTimer(float deltaTime) { directionChangeTimer += deltaTime; }
void Ghost::ResetDirectionTimer() { directionChangeTimer = 0.0f; }
float Ghost::GetDirectionTimer() const { return directionChangeTimer; }
float Ghost::GetDirectionCooldown() const { return directionChangeCooldown; }
void Ghost::SetDirectionCooldown(float cooldown) { directionChangeCooldown = cooldown; }

bool Ghost::IsInSpawn() const { return inSpawn; }
void Ghost::SetInSpawn(bool value) { inSpawn = value; }

void Ghost::HandleSpecialBehavior(Map* map, unsigned int& score, GameState& state) {
    if (IsInSpawn() && GetXPosition() == std::get<0>(map->GetExitPos()) && GetYPosition() == std::get<1>(map->GetExitPos())) {
        SetInSpawn(false);
        ResetDirectionTimer();
    }
}