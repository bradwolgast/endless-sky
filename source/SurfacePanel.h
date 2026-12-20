/* SurfacePanel.h
Copyright (c) 2026 by the Endless Sky contributors

Endless Sky is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later version.

Endless Sky is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

#include "Panel.h"

#include "Point.h"

#include <cstdint>
#include <random>
#include <string>
#include <vector>

class Planet;
class PlayerInfo;



// A full-screen panel that lets the player step out of their ship and walk
// around a procedurally generated stretch of the planet they landed on. The
// terrain, settlements, wildlife and alien inhabitants are all generated from
// the planet's name, so a given planet always looks the same.
class SurfacePanel : public Panel {
public:
	// Whether it makes sense to walk around on the given planet (not a station or wormhole).
	static bool CanExplore(const Planet &planet);


public:
	explicit SurfacePanel(PlayerInfo &player);

	virtual void Step() override;
	virtual void Draw() override;


protected:
	virtual bool KeyDown(SDL_Keycode key, Uint16 mod, const Command &command, bool isNewPress) override;
	virtual bool Click(int x, int y, MouseButton button, int clicks) override;


private:
	// Something standing in the world: a tree, a rock, a glowing shard, a buried cache...
	struct Prop {
		Point pos;
		int type = 0;
		float size = 10.f;
		int variant = 0;
		bool solid = false;
		bool taken = false;
	};

	// An alien inhabitant of the planet.
	struct Npc {
		std::string name;
		int species = 0;
		int personality = 0;
		int role = 0;
		Point pos;
		Point home;
		Point target;
		int wait = 0;
		int facing = 1;
		bool moving = false;
		bool stationary = false;
		int met = 0;
		int friendship = 0;
		float hue = 0.f;
		float phase = 0.f;
		uint32_t salt = 0;
	};

	// One selectable line in a conversation.
	struct Option {
		std::string label;
		int action = 0;
	};

	// World generation.
	void Generate();
	void BuildSettlement(std::mt19937 &rng, std::vector<Point> &doorFronts);
	void BuildProps(std::mt19937 &rng);
	void BuildNpcs(std::mt19937 &rng, const std::vector<Point> &doorFronts);
	bool FindSpot(std::mt19937 &rng, Point &result, double minDistFromCenter, double maxDistFromCenter) const;
	void ComputeReachability(std::vector<char> &out) const;

	// Simulation.
	bool IsSolidTile(int x, int y) const;
	bool Collides(const Point &pos, double radius, int ignoreNpc = -1) const;
	void MovePlayer(const Point &delta);
	void StepNpcs();
	void CollectShards();

	// Interaction.
	void Interact();
	int NearestNpc(double range) const;
	int FindTarget(int &index) const;
	void OpenDialogue(int npcIndex);
	void ChooseOption(int index);
	void BuildOptions();
	void SetSpeech(const std::string &text);
	std::string Expand(const std::string &text, const Npc &npc) const;
	void Toast(const std::string &text);
	void Leave();

	// Drawing.
	void DrawTerrain(const Point &camera) const;
	void DrawWorld(const Point &camera) const;
	void DrawBeing(const Point &pos, const Npc *npc) const;
	void DrawHud() const;
	void DrawMinimap() const;
	void DrawDialogue() const;
	double Daylight() const;


private:
	PlayerInfo &player;
	const Planet *planet = nullptr;

	// The world.
	uint32_t seed = 0;
	int biome = 0;
	std::vector<uint8_t> tiles;
	std::vector<uint8_t> shade;
	std::vector<uint8_t> building;
	std::vector<Prop> props;
	std::vector<Npc> npcs;
	std::vector<Point> outposts;
	std::vector<char> reachable;
	std::vector<uint32_t> roofColors;
	Point landingPad;

	// The player.
	Point position;
	int facing = 1;
	bool moving = false;
	int shards = 0;
	std::vector<std::string> souvenirs;
	int64_t earned = 0;
	bool cacheKnown = false;
	bool cacheOpened = false;
	bool shardsRevealed = false;

	// Dialogue state.
	int talking = -1;
	std::string speech;
	std::vector<Option> options;

	// Misc.
	int tick = 0;
	std::mt19937 runtimeRng;
	std::string toast;
	int toastTimer = 0;
};

