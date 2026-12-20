/* SurfacePanel.cpp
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

#include "SurfacePanel.h"

#include "Color.h"
#include "Command.h"
#include "GameData.h"
#include "Government.h"
#include "Message.h"
#include "Messages.h"
#include "Planet.h"
#include "PlayerInfo.h"
#include "Screen.h"
#include "Ship.h"
#include "System.h"
#include "UI.h"
#include "image/Sprite.h"
#include "shader/FillShader.h"
#include "shader/RingShader.h"
#include "shader/SpriteShader.h"
#include "text/Font.h"
#include "text/FontSet.h"
#include "text/Format.h"
#include "text/WrappedText.h"

#include <algorithm>
#include <array>
#include <cmath>

using namespace std;

namespace {
	constexpr int MAP = 128;
	constexpr int TILE = 40;
	constexpr double WORLD = MAP * TILE;
	constexpr double PI = 3.14159265358979323846;
	constexpr double PLAYER_RADIUS = 9.;
	constexpr double NPC_RADIUS = 10.;
	constexpr double SHIP_RADIUS = 64.;
	constexpr double TALK_RANGE = 62.;
	constexpr int CENTER = MAP / 2;

	enum Tile : uint8_t {
		DEEP, SHALLOW, SAND, GROUND, GROUND2, ROCK, HIGH, BLOCK, PATH, PAD, WALL, ROOF, DOOR, TILE_COUNT
	};

	enum PropType {
		P_TREE, P_ROCK, P_SPIKE, P_FLOWER, P_SHARD, P_CACHE, P_PILLAR
	};

	enum Species {
		ZERRIK, GLORP, SKREE, QUARTZAN, OOLOO, WISP, SPECIES_COUNT
	};

	enum Role {
		LOCAL, MERCHANT, ELDER, SCOUT, COLLECTOR
	};

	enum Action {
		A_BYE, A_PLANET, A_RUMOR, A_SELF, A_SELL, A_BUY, A_TREASURE, A_GIFT, A_SHARDS, A_CHAT
	};

	enum BiomeId {
		TEMPERATE, DESERT, TUNDRA, OCEAN, VOLCANIC, ALPINE, MIST, BIOME_COUNT
	};

	enum Target {
		T_NONE, T_NPC, T_CACHE, T_SHIP
	};

	struct Biome {
		const char *name;
		array<Color, TILE_COUNT> tile;
		Color plant;
		Color plant2;
		Color trunk;
		float water;
		float mountain;
		float density;
		bool rimWater;
		int plantShape;
		const char *flavor;
	};

	Color C(float r, float g, float b, float a = 1.f)
	{
		return Color(r, g, b, a);
	}

	const array<Biome, BIOME_COUNT> &Biomes()
	{
		//                  deep               shallow            sand               ground
		//                  ground2            rock               high               block
		//                  path               pad                wall               roof               door
		static const array<Biome, BIOME_COUNT> biomes = {{
			{"Temperate Meadows",
				{C(.07f, .21f, .44f), C(.14f, .40f, .60f), C(.76f, .70f, .50f), C(.25f, .50f, .22f),
				 C(.20f, .43f, .18f), C(.46f, .46f, .43f), C(.54f, .56f, .50f), C(.34f, .32f, .33f),
				 C(.60f, .52f, .36f), C(.42f, .44f, .48f), C(.25f, .22f, .20f), C(.55f, .25f, .20f), C(.08f, .06f, .05f)},
				C(.10f, .34f, .12f), C(.22f, .52f, .20f), C(.30f, .20f, .10f),
				.30f, .80f, .060f, false, 0,
				"The meadows are gentle, but I wouldn't wander the far woods after dusk."},
			{"Arid Wastes",
				{C(.15f, .30f, .40f), C(.30f, .50f, .50f), C(.86f, .73f, .46f), C(.79f, .62f, .36f),
				 C(.72f, .53f, .31f), C(.56f, .40f, .30f), C(.66f, .50f, .36f), C(.46f, .30f, .22f),
				 C(.62f, .48f, .30f), C(.55f, .50f, .45f), C(.30f, .22f, .16f), C(.50f, .30f, .22f), C(.10f, .07f, .05f)},
				C(.20f, .46f, .20f), C(.36f, .56f, .24f), C(.30f, .22f, .12f),
				.14f, .80f, .030f, false, 1,
				"Stay out of the dunes at midday. The sand remembers every footstep... and every bone."},
			{"Frozen Tundra",
				{C(.18f, .33f, .55f), C(.50f, .70f, .86f), C(.72f, .80f, .88f), C(.86f, .91f, .96f),
				 C(.78f, .85f, .92f), C(.55f, .60f, .66f), C(.68f, .74f, .80f), C(.44f, .50f, .60f),
				 C(.66f, .70f, .76f), C(.50f, .54f, .60f), C(.22f, .24f, .30f), C(.30f, .45f, .60f), C(.06f, .08f, .12f)},
				C(.14f, .34f, .30f), C(.30f, .52f, .44f), C(.25f, .18f, .12f),
				.26f, .80f, .045f, false, 2,
				"The cold here is patient. It waits for the careless."},
			{"Island Archipelago",
				{C(.05f, .20f, .46f), C(.12f, .46f, .64f), C(.88f, .82f, .60f), C(.30f, .62f, .28f),
				 C(.24f, .54f, .24f), C(.48f, .48f, .46f), C(.50f, .56f, .46f), C(.36f, .36f, .36f),
				 C(.70f, .60f, .42f), C(.46f, .48f, .52f), C(.28f, .24f, .20f), C(.20f, .50f, .55f), C(.08f, .06f, .05f)},
				C(.12f, .42f, .16f), C(.26f, .60f, .24f), C(.34f, .22f, .12f),
				.52f, .86f, .055f, true, 0,
				"Most of our world is water. The land you stand on is a gift of the tides."},
			{"Volcanic Badlands",
				{C(.90f, .26f, .04f), C(.55f, .20f, .08f), C(.32f, .27f, .24f), C(.19f, .16f, .15f),
				 C(.26f, .19f, .16f), C(.36f, .30f, .28f), C(.30f, .24f, .22f), C(.12f, .10f, .10f),
				 C(.40f, .34f, .30f), C(.30f, .30f, .34f), C(.10f, .08f, .08f), C(.38f, .20f, .16f), C(.04f, .03f, .03f)},
				C(.10f, .08f, .08f), C(.80f, .30f, .06f), C(.18f, .12f, .10f),
				.24f, .78f, .035f, false, 4,
				"The ground sings when the lava stirs. Keep to the dark rock."},
			{"Alpine Highlands",
				{C(.08f, .22f, .42f), C(.16f, .40f, .56f), C(.62f, .60f, .52f), C(.32f, .46f, .30f),
				 C(.26f, .38f, .26f), C(.50f, .50f, .50f), C(.60f, .62f, .60f), C(.40f, .40f, .44f),
				 C(.55f, .50f, .40f), C(.44f, .46f, .50f), C(.24f, .22f, .20f), C(.45f, .32f, .22f), C(.08f, .06f, .05f)},
				C(.12f, .30f, .16f), C(.20f, .42f, .24f), C(.30f, .20f, .10f),
				.20f, .64f, .045f, false, 2,
				"The peaks hide old caves. Some say the shards grow thickest up there."},
			{"Glowing Mist Moors",
				{C(.12f, .08f, .28f), C(.26f, .22f, .48f), C(.58f, .48f, .68f), C(.44f, .30f, .54f),
				 C(.37f, .24f, .48f), C(.40f, .36f, .50f), C(.52f, .46f, .62f), C(.28f, .22f, .38f),
				 C(.60f, .52f, .70f), C(.48f, .48f, .56f), C(.20f, .16f, .26f), C(.30f, .55f, .60f), C(.06f, .04f, .10f)},
				C(.20f, .62f, .56f), C(.42f, .90f, .76f), C(.26f, .20f, .34f),
				.28f, .80f, .060f, false, 3,
				"The fog glows at night. It carries whispers. Don't answer them."},
		}};
		return biomes;
	}

	const char *const SPECIES_NAMES[SPECIES_COUNT] = {"Zerrik", "Glorp", "Skree", "Quartzan", "Ooloo", "Wisp"};
	const char *const SPECIES_BLURBS[SPECIES_COUNT] = {
		"tall, patient builders of stone cities",
		"gentle gliders who think with their whole bodies",
		"quick little traders who count everything twice",
		"living crystal, slow to speak and slower to forget",
		"sea-born wanderers with very long memories",
		"light that learned to be curious"};
	const float SPECIES_HUES[SPECIES_COUNT] = {.06f, .30f, .98f, .52f, .78f, .13f};

	const char *const PERSONALITIES[] = {"cheerful", "grumpy", "curious", "mystic", "greedy", "stoic"};
	const char *const ROLE_NAMES[] = {"Local", "Merchant", "Elder", "Scout", "Shard buyer"};

	const vector<vector<string>> &Greetings()
	{
		static const vector<vector<string>> lines = {
			{"Well met, {PLAYER}! What a splendid day on {PLANET}!",
				"Ah, a visitor from the stars! Welcome, welcome!"},
			{"Hmph. Another off-worlder. Make it quick.",
				"You're standing in my light, spacer."},
			{"Oh! That ship by the pad, is that yours? Tell me everything!",
				"Fascinating. You walk so differently from us."},
			{"The winds whispered that you would come, {PLAYER}.",
				"I felt your ship's song before I saw it."},
			{"Credits make the world turn, friend. Got any?",
				"A customer! ...or are you only looking?"},
			{"Greetings.",
				"You are welcome here. Speak."}};
		return lines;
	}

	const char *const RETURNING[] = {
		"Back again, {PLAYER}?",
		"Ah, you. What now?",
		"We meet once more."};

	const char *const CHATTER[] = {
		"They say a planet only seems quiet to those who aren't listening.",
		"I once saw two moons trade places. Nobody believed me, so I stopped telling people.",
		"If you ever stop walking, the horizon stops moving away. I don't recommend it.",
		"Every ship that lands here leaves something behind, even if it's only a footprint.",
		"Do you ever wonder who named the stars? I always figured it was someone lonely.",
		"The best conversations happen when neither party is in a hurry.",
		"I'd tell you a secret, but it's more fun to keep it where it is.",
		"Odd thing about your kind: you always look up when you're thinking."};

	const char *const SOUVENIRS[] = {
		"carved {PLANET} figurine", "jar of glowing moss", "sky-glass pendant", "tin of local spice",
		"woven festival ribbon", "polished sunstone", "hand-drawn star chart", "singing pebble"};

	// Hashing and noise, so that the same planet always generates the same terrain.
	uint32_t HashString(const string &s)
	{
		uint32_t h = 2166136261u;
		for(unsigned char c : s)
		{
			h ^= c;
			h *= 16777619u;
		}
		return h;
	}

	uint32_t HashInts(uint32_t a, uint32_t b, uint32_t c)
	{
		uint32_t h = a * 374761393u + b * 668265263u + c * 2246822519u;
		h = (h ^ (h >> 13)) * 1274126177u;
		return h ^ (h >> 16);
	}

	double Rand01(uint32_t h)
	{
		return (h & 0xFFFFFF) / 16777216.;
	}

	double ValueNoise(double x, double y, uint32_t seed)
	{
		const int xi = static_cast<int>(floor(x));
		const int yi = static_cast<int>(floor(y));
		double fx = x - xi;
		double fy = y - yi;
		fx = fx * fx * (3. - 2. * fx);
		fy = fy * fy * (3. - 2. * fy);
		const double v00 = Rand01(HashInts(xi, yi, seed));
		const double v10 = Rand01(HashInts(xi + 1, yi, seed));
		const double v01 = Rand01(HashInts(xi, yi + 1, seed));
		const double v11 = Rand01(HashInts(xi + 1, yi + 1, seed));
		return (v00 * (1. - fx) + v10 * fx) * (1. - fy) + (v01 * (1. - fx) + v11 * fx) * fy;
	}

	double Fbm(double x, double y, uint32_t seed)
	{
		double sum = 0.;
		double amp = .5;
		double freq = 1.;
		for(int i = 0; i < 4; ++i)
		{
			sum += amp * ValueNoise(x * freq, y * freq, seed + i * 101u);
			amp *= .5;
			freq *= 2.;
		}
		return sum / .9375;
	}

	Color Hsv(float h, float s, float v, float a = 1.f)
	{
		h -= floor(h);
		const int i = static_cast<int>(h * 6.f);
		const float f = h * 6.f - i;
		const float p = v * (1.f - s);
		const float q = v * (1.f - f * s);
		const float t = v * (1.f - (1.f - f) * s);
		switch(i % 6)
		{
		case 0: return Color(v, t, p, a);
		case 1: return Color(q, v, p, a);
		case 2: return Color(p, v, t, a);
		case 3: return Color(p, q, v, a);
		case 4: return Color(t, p, v, a);
		default: return Color(v, p, q, a);
		}
	}

	Color Shift(const Color &c, float amount)
	{
		const float *v = c.Get();
		return Color(clamp(v[0] + amount, 0.f, 1.f), clamp(v[1] + amount, 0.f, 1.f),
			clamp(v[2] + amount, 0.f, 1.f), 1.f);
	}

	Color Scale(const Color &c, float factor)
	{
		const float *v = c.Get();
		return Color(clamp(v[0] * factor, 0.f, 1.f), clamp(v[1] * factor, 0.f, 1.f),
			clamp(v[2] * factor, 0.f, 1.f), 1.f);
	}

	string Capitalize(string s)
	{
		if(!s.empty())
			s[0] = static_cast<char>(toupper(static_cast<unsigned char>(s[0])));
		return s;
	}

	string MakeName(mt19937 &rng)
	{
		static const char *const SYLLABLES[] = {"ka", "ze", "mor", "thu", "ix", "lo", "vra", "shi", "ne", "qua",
			"bel", "dru", "om", "tal", "fen", "ry", "zu", "pa", "gor", "ei", "sa", "tho", "ul", "ba"};
		constexpr size_t COUNT = sizeof(SYLLABLES) / sizeof(SYLLABLES[0]);
		string name;
		const int parts = 2 + rng() % 2;
		for(int i = 0; i < parts; ++i)
			name += SYLLABLES[rng() % COUNT];
		return Capitalize(name);
	}

	void Replace(string &text, const string &token, const string &value)
	{
		size_t pos = 0;
		while((pos = text.find(token, pos)) != string::npos)
		{
			text.replace(pos, token.size(), value);
			pos += value.size();
		}
	}

	int PickBiome(const Planet &planet, uint32_t seed)
	{
		const Sprite *sprite = planet.Landscape();
		const string name = sprite ? sprite->Name() : "";
		auto has = [&name](const char *key) { return name.find(key) != string::npos; };
		if(has("snow"))
			return TUNDRA;
		if(has("lava"))
			return VOLCANIC;
		if(has("desert") || has("dune") || has("canyon") || has("badlands") || has("mars"))
			return DESERT;
		if(has("water") || has("sea") || has("beach"))
			return OCEAN;
		if(has("mountain"))
			return ALPINE;
		if(has("fog") || has("cloud") || has("space"))
			return MIST;
		if(has("forest") || has("fields") || has("hills") || has("valley") || has("sky") || has("city"))
			return TEMPERATE;
		return seed % BIOME_COUNT;
	}

	string Direction(const Point &d)
	{
		static const char *const NAMES[8] = {"E", "SE", "S", "SW", "W", "NW", "N", "NE"};
		const double angle = atan2(d.Y(), d.X());
		const int index = (static_cast<int>(round(angle / (PI / 4.))) + 8) % 8;
		return NAMES[index];
	}
}



bool SurfacePanel::CanExplore(const Planet &planet)
{
	if(planet.IsWormhole())
		return false;
	const Sprite *sprite = planet.Landscape();
	return !(sprite && sprite->Name().find("station") != string::npos);
}



SurfacePanel::SurfacePanel(PlayerInfo &player)
	: player(player), planet(player.GetPlanet()), runtimeRng(random_device{}())
{
	SetIsFullScreen(true);
	SetTrapAllEvents(true);

	if(planet)
	{
		const string systemName = planet->GetSystem() ? planet->GetSystem()->TrueName() : string();
		seed = HashString(planet->TrueName() + "/" + systemName);
		biome = PickBiome(*planet, seed);
	}
	Generate();
	Toast("You step out onto " + (planet ? planet->DisplayName() : string("the surface")) + ".");
}



// ---------------------------------------------------------------------------------------------------------------------
// World generation.
// ---------------------------------------------------------------------------------------------------------------------

void SurfacePanel::Generate()
{
	const Biome &b = Biomes()[biome];
	mt19937 rng(seed);

	tiles.assign(MAP * MAP, GROUND);
	shade.assign(MAP * MAP, 0);
	building.assign(MAP * MAP, 0);
	props.clear();
	npcs.clear();
	outposts.clear();
	roofColors.clear();

	// Base terrain from layered noise: height decides water/mountains, moisture decides ground type.
	for(int y = 0; y < MAP; ++y)
		for(int x = 0; x < MAP; ++x)
		{
			double h = Fbm(x * .045, y * .045, seed);
			const double m = Fbm(x * .07 + 37., y * .07 + 91., seed ^ 0x9e3779b9u);
			const double dx = (x + .5 - MAP / 2.) / (MAP / 2.);
			const double dy = (y + .5 - MAP / 2.) / (MAP / 2.);
			const double rim = pow(max(fabs(dx), fabs(dy)), 4.) * .8;
			h += b.rimWater ? -rim : rim;

			uint8_t t;
			if(h < b.water)
				t = DEEP;
			else if(h < b.water + .035)
				t = SHALLOW;
			else if(h < b.water + .07)
				t = SAND;
			else if(h > b.mountain)
				t = BLOCK;
			else if(h > b.mountain - .07)
				t = HIGH;
			else if(m < .27)
				t = ROCK;
			else
				t = m > .55 ? GROUND2 : GROUND;

			if(x < 2 || y < 2 || x >= MAP - 2 || y >= MAP - 2)
				t = b.rimWater ? DEEP : BLOCK;

			tiles[y * MAP + x] = t;
			shade[y * MAP + x] = HashInts(x, y, seed + 5) & 0xFF;
		}

	// Flatten a roughly circular clearing in the middle for the landing site.
	for(int y = 0; y < MAP; ++y)
		for(int x = 0; x < MAP; ++x)
		{
			const double dist = hypot(x + .5 - CENTER, y + .5 - CENTER);
			const double radius = 11. + 3. * (ValueNoise(x * .35, y * .35, seed + 7) - .5);
			uint8_t &t = tiles[y * MAP + x];
			if(dist < radius && (t == DEEP || t == SHALLOW || t == BLOCK || t == HIGH || t == ROCK || t == SAND))
				t = ((x + y) & 1) ? GROUND : GROUND2;
		}
	for(int y = CENTER - 3; y < CENTER + 3; ++y)
		for(int x = CENTER - 3; x < CENTER + 3; ++x)
			tiles[y * MAP + x] = PAD;
	landingPad = Point(CENTER * TILE, CENTER * TILE);
	position = Point(CENTER * TILE, (CENTER + 4) * TILE);

	vector<Point> doorFronts;
	BuildSettlement(rng, doorFronts);
	BuildProps(rng);
	BuildNpcs(rng, doorFronts);
}



void SurfacePanel::ComputeReachability(vector<char> &out) const
{
	out.assign(MAP * MAP, 0);
	vector<int> stack;
	const int start = (CENTER + 4) * MAP + CENTER;
	stack.push_back(start);
	out[start] = 1;
	while(!stack.empty())
	{
		const int i = stack.back();
		stack.pop_back();
		const int x = i % MAP;
		const int y = i / MAP;
		const int nx[4] = {x + 1, x - 1, x, x};
		const int ny[4] = {y, y, y + 1, y - 1};
		for(int k = 0; k < 4; ++k)
		{
			if(nx[k] < 0 || ny[k] < 0 || nx[k] >= MAP || ny[k] >= MAP)
				continue;
			const int j = ny[k] * MAP + nx[k];
			if(out[j] || IsSolidTile(nx[k], ny[k]))
				continue;
			out[j] = 1;
			stack.push_back(j);
		}
	}
}



bool SurfacePanel::FindSpot(mt19937 &rng, Point &result, double minDist, double maxDist) const
{
	for(int attempt = 0; attempt < 400; ++attempt)
	{
		const int x = 4 + rng() % (MAP - 8);
		const int y = 4 + rng() % (MAP - 8);
		const double dist = hypot(x + .5 - CENTER, y + .5 - CENTER);
		if(dist < minDist || dist > maxDist)
			continue;
		const int i = y * MAP + x;
		if(!reachable.empty() && !reachable[i])
			continue;
		const uint8_t t = tiles[i];
		if(t != GROUND && t != GROUND2 && t != SAND && t != ROCK && t != HIGH && t != PATH)
			continue;
		result = Point((x + .2 + .6 * Rand01(rng())) * TILE, (y + .2 + .6 * Rand01(rng())) * TILE);
		return true;
	}
	return false;
}



void SurfacePanel::BuildSettlement(mt19937 &rng, vector<Point> &doorFronts)
{
	const bool inhabited = planet && planet->IsInhabited();
	const Biome &b = Biomes()[biome];

	// Places a building with its door facing towards (towardX, towardY). Returns the tile in front of the door.
	auto addBuilding = [&](int x0, int y0, int bw, int bh, double towardX, double towardY, bool ruin) -> bool
	{
		for(int y = y0 - 1; y <= y0 + bh; ++y)
			for(int x = x0 - 1; x <= x0 + bw; ++x)
			{
				if(x < 3 || y < 3 || x >= MAP - 3 || y >= MAP - 3)
					return false;
				const int i = y * MAP + x;
				if(tiles[i] == PAD || tiles[i] == ROOF || tiles[i] == DOOR || tiles[i] == DEEP || tiles[i] == BLOCK)
					return false;
			}
		if(roofColors.size() >= 250)
			return false;

		const int id = static_cast<int>(roofColors.size()) + 1;
		Color roof = ruin ? Hsv(.08f, .08f, .35f + .1f * Rand01(rng()))
			: Shift(b.tile[ROOF], static_cast<float>(Rand01(rng()) - .5) * .25f);
		const float *rgb = roof.Get();
		roofColors.push_back((static_cast<uint32_t>(rgb[0] * 255.f) << 16)
			| (static_cast<uint32_t>(rgb[1] * 255.f) << 8) | static_cast<uint32_t>(rgb[2] * 255.f));

		for(int y = y0; y < y0 + bh; ++y)
			for(int x = x0; x < x0 + bw; ++x)
			{
				tiles[y * MAP + x] = ROOF;
				building[y * MAP + x] = id;
			}

		int doorX, doorY, frontX, frontY;
		if(fabs(towardX) > fabs(towardY))
		{
			const int dir = towardX > 0. ? 1 : -1;
			doorX = dir > 0 ? x0 + bw - 1 : x0;
			doorY = y0 + bh / 2;
			frontX = doorX + dir;
			frontY = doorY;
		}
		else
		{
			const int dir = towardY > 0. ? 1 : -1;
			doorY = dir > 0 ? y0 + bh - 1 : y0;
			doorX = x0 + bw / 2;
			frontX = doorX;
			frontY = doorY + dir;
		}
		tiles[doorY * MAP + doorX] = DOOR;
		if(tiles[frontY * MAP + frontX] != PAD && tiles[frontY * MAP + frontX] != ROOF)
			tiles[frontY * MAP + frontX] = PATH;
		doorFronts.emplace_back((frontX + .5) * TILE, (frontY + .5) * TILE);
		return true;
	};

	// The main settlement ringing the landing pad.
	const int count = inhabited ? 6 + static_cast<int>(rng() % 3) : 2;
	const double offset = Rand01(rng()) * 2. * PI;
	for(int i = 0; i < count; ++i)
	{
		const double angle = offset + (i + .4 * (Rand01(rng()) - .5)) * 2. * PI / count;
		const double radius = 8.5 + (rng() % 2);
		const double cx = CENTER + cos(angle) * radius;
		const double cy = CENTER + sin(angle) * radius;
		const int bw = 3 + rng() % 2;
		const int bh = 3;
		addBuilding(static_cast<int>(round(cx - bw / 2.)), static_cast<int>(round(cy - bh / 2.)),
			bw, bh, CENTER - cx, CENTER - cy, !inhabited);
	}

	// Connect every door to the pad with a trodden path.
	if(inhabited)
		for(const Point &front : doorFronts)
		{
			int x = static_cast<int>(front.X() / TILE);
			int y = static_cast<int>(front.Y() / TILE);
			auto pave = [&](int px, int py)
			{
				if(px < 0 || py < 0 || px >= MAP || py >= MAP)
					return;
				uint8_t &t = tiles[py * MAP + px];
				if(t == GROUND || t == GROUND2 || t == SAND || t == ROCK || t == HIGH || t == SHALLOW)
					t = PATH;
			};
			int guard = 0;
			while((x != CENTER || y != CENTER) && ++guard < 200)
			{
				pave(x, y);
				if(x != CENTER && (abs(x - CENTER) > abs(y - CENTER) || y == CENTER))
				{
					pave(x, y + 1);
					x += x < CENTER ? 1 : -1;
				}
				else
				{
					pave(x + 1, y);
					y += y < CENTER ? 1 : -1;
				}
			}
		}

	// Now that the main site is laid out, find places that can actually be walked to for the outposts.
	ComputeReachability(reachable);
	const int outpostCount = inhabited ? 3 : 1;
	for(int i = 0; i < outpostCount; ++i)
	{
		Point spot;
		if(!FindSpot(rng, spot, 24., 56.))
			continue;
		bool tooClose = false;
		for(const Point &other : outposts)
			if((other - spot).Length() < 20. * TILE)
				tooClose = true;
		if(tooClose)
			continue;

		const int sx = static_cast<int>(spot.X() / TILE);
		const int sy = static_cast<int>(spot.Y() / TILE);
		for(int y = sy - 4; y <= sy + 4; ++y)
			for(int x = sx - 4; x <= sx + 4; ++x)
			{
				if(x < 3 || y < 3 || x >= MAP - 3 || y >= MAP - 3 || hypot(x - sx, y - sy) > 4.2)
					continue;
				uint8_t &t = tiles[y * MAP + x];
				if(t == DEEP || t == SHALLOW || t == BLOCK || t == HIGH || t == ROCK || t == SAND)
					t = ((x + y) & 1) ? GROUND : GROUND2;
			}
		if(addBuilding(sx - 1, sy - 2, 3, 3, CENTER - sx, CENTER - sy, !inhabited))
			outposts.emplace_back(spot);
	}
	ComputeReachability(reachable);
}



void SurfacePanel::BuildProps(mt19937 &rng)
{
	const Biome &b = Biomes()[biome];

	for(int y = 3; y < MAP - 3; ++y)
		for(int x = 3; x < MAP - 3; ++x)
		{
			const uint8_t t = tiles[y * MAP + x];
			if(hypot(x + .5 - CENTER, y + .5 - CENTER) < 12.5)
				continue;
			bool nearOutpost = false;
			for(const Point &o : outposts)
				if(hypot(x + .5 - o.X() / TILE, y + .5 - o.Y() / TILE) < 5.)
					nearOutpost = true;
			if(nearOutpost)
				continue;

			const double r = Rand01(HashInts(x, y, seed + 1));
			const double r2 = Rand01(HashInts(x, y, seed + 2));
			const double m = Fbm(x * .07 + 37., y * .07 + 91., seed ^ 0x9e3779b9u);
			Prop prop;
			prop.pos = Point((x + .15 + .7 * r2) * TILE, (y + .15 + .7 * Rand01(HashInts(x, y, seed + 3))) * TILE);
			prop.variant = HashInts(x, y, seed + 4) & 0xFF;

			if((t == GROUND || t == GROUND2) && r < b.density * (m + .35))
			{
				prop.type = P_TREE;
				prop.size = 11.f + static_cast<float>(r2) * 7.f;
				prop.solid = true;
			}
			else if((t == GROUND || t == GROUND2) && r > .97)
			{
				prop.type = P_SPIKE;
				prop.size = 6.f + static_cast<float>(r2) * 4.f;
			}
			else if((t == GROUND || t == GROUND2) && r > .90 && m > .5)
			{
				prop.type = P_FLOWER;
				prop.size = 2.f;
			}
			else if(t == ROCK && r < .10)
			{
				prop.type = P_ROCK;
				prop.size = 7.f + static_cast<float>(r2) * 8.f;
				prop.solid = true;
			}
			else if((t == HIGH || t == SAND) && r < .035)
			{
				prop.type = P_ROCK;
				prop.size = 6.f + static_cast<float>(r2) * 6.f;
				prop.solid = true;
			}
			else
				continue;
			props.push_back(prop);
		}

	// Glowing shards that can be collected and sold. They grow in small clusters.
	auto addShard = [this](const Point &at)
	{
		if(IsSolidTile(static_cast<int>(at.X() / TILE), static_cast<int>(at.Y() / TILE)))
			return;
		Prop prop;
		prop.pos = at;
		prop.type = P_SHARD;
		prop.size = 8.f;
		prop.variant = static_cast<int>(HashInts(static_cast<uint32_t>(at.X()), static_cast<uint32_t>(at.Y()), 9) & 0xFF);
		props.push_back(prop);
	};
	for(int i = 0; i < 12; ++i)
	{
		Point spot;
		if(!FindSpot(rng, spot, 15., 62.))
			continue;
		const int n = 2 + rng() % 3;
		for(int k = 0; k < n; ++k)
			addShard(spot + Point((Rand01(rng()) - .5) * 90., (Rand01(rng()) - .5) * 90.));
	}
	for(int i = 0; i < 10; ++i)
	{
		Point spot;
		if(FindSpot(rng, spot, 10., 62.))
			addShard(spot);
	}

	// A buried cache, marked by a ring of old pillars.
	Point cache;
	if(FindSpot(rng, cache, 36., 62.) || FindSpot(rng, cache, 18., 62.))
	{
		// Clear any plants that would be on top of it.
		props.erase(remove_if(props.begin(), props.end(), [&cache](const Prop &p) {
			return (p.pos - cache).Length() < 60. && p.type != P_SHARD; }), props.end());
		Prop prop;
		prop.pos = cache;
		prop.type = P_CACHE;
		prop.size = 11.f;
		props.push_back(prop);
		for(int k = 0; k < 4; ++k)
		{
			const double angle = k * PI / 2. + PI / 4.;
			Prop pillar;
			pillar.pos = cache + Point(cos(angle), sin(angle)) * 44.;
			pillar.type = P_PILLAR;
			pillar.size = 7.f;
			pillar.solid = true;
			if(!IsSolidTile(static_cast<int>(pillar.pos.X() / TILE), static_cast<int>(pillar.pos.Y() / TILE)))
				props.push_back(pillar);
		}
	}
}



void SurfacePanel::BuildNpcs(mt19937 &rng, const vector<Point> &doorFronts)
{
	const bool inhabited = planet && planet->IsInhabited();

	auto make = [&](const Point &at, int role, bool stationary, int speciesOverride = -1)
	{
		Npc npc;
		npc.name = MakeName(rng);
		npc.species = speciesOverride >= 0 ? speciesOverride : static_cast<int>(rng() % SPECIES_COUNT);
		npc.personality = static_cast<int>(rng() % 6);
		npc.role = role;
		npc.pos = at;
		npc.home = at;
		npc.target = at;
		npc.stationary = stationary;
		npc.hue = SPECIES_HUES[npc.species] + static_cast<float>(Rand01(rng())) * .12f;
		npc.phase = static_cast<float>(Rand01(rng())) * 6.28f;
		npc.facing = (rng() & 1) ? 1 : -1;
		npc.wait = rng() % 120;
		npc.salt = rng();
		if(role == MERCHANT)
			npc.personality = (rng() & 1) ? 4 : 0;
		if(role == ELDER)
			npc.personality = (rng() & 1) ? 3 : 5;
		npcs.push_back(npc);
	};

	if(!inhabited)
	{
		// A few hermits and survivors scattered across the wilderness.
		for(int i = 0; i < 3; ++i)
		{
			Point spot;
			if(FindSpot(rng, spot, 6., 40.))
				make(spot, i == 0 ? ELDER : (i == 1 ? SCOUT : LOCAL), false);
		}
		return;
	}

	// The shard buyer works right next to the landing pad.
	make(Point((CENTER + 4.6) * TILE, (CENTER + 1.) * TILE), COLLECTOR, true);

	// Door-keepers.
	int index = 0;
	for(const Point &front : doorFronts)
	{
		if(index >= 8)
			break;
		const int role = index == 0 ? MERCHANT : (index == 1 ? MERCHANT : (index == 2 ? ELDER : LOCAL));
		make(front, role, role != LOCAL);
		++index;
	}

	// Scouts and townsfolk milling about.
	for(int i = 0; i < 2; ++i)
	{
		Point spot;
		if(FindSpot(rng, spot, 3., 16.))
			make(spot, SCOUT, false);
	}
	for(int i = 0; i < 8; ++i)
	{
		Point spot;
		if(FindSpot(rng, spot, 3., 20.))
			make(spot, LOCAL, false);
	}

	// Each outpost has a resident elder or scout and a hanger-on.
	int k = 0;
	for(const Point &outpost : outposts)
	{
		const Point door = outpost + Point(0., 2.2 * TILE);
		make(door, (k++ & 1) ? SCOUT : ELDER, true);
		make(door + Point(1.4 * TILE, .3 * TILE), LOCAL, false);
	}

	// Drop anybody who ended up inside something solid.
	npcs.erase(remove_if(npcs.begin(), npcs.end(), [this](const Npc &n) {
		return Collides(n.pos, NPC_RADIUS); }), npcs.end());
}



// ---------------------------------------------------------------------------------------------------------------------
// Simulation.
// ---------------------------------------------------------------------------------------------------------------------

bool SurfacePanel::IsSolidTile(int x, int y) const
{
	if(x < 0 || y < 0 || x >= MAP || y >= MAP)
		return true;
	const uint8_t t = tiles[y * MAP + x];
	return t == DEEP || t == BLOCK || t == WALL || t == ROOF;
}



bool SurfacePanel::Collides(const Point &pos, double radius, int ignoreNpc) const
{
	// Terrain.
	const int x0 = static_cast<int>(floor((pos.X() - radius) / TILE));
	const int x1 = static_cast<int>(floor((pos.X() + radius) / TILE));
	const int y0 = static_cast<int>(floor((pos.Y() - radius) / TILE));
	const int y1 = static_cast<int>(floor((pos.Y() + radius) / TILE));
	for(int y = y0; y <= y1; ++y)
		for(int x = x0; x <= x1; ++x)
			if(IsSolidTile(x, y))
			{
				const double nearestX = clamp(pos.X(), static_cast<double>(x * TILE), static_cast<double>((x + 1) * TILE));
				const double nearestY = clamp(pos.Y(), static_cast<double>(y * TILE), static_cast<double>((y + 1) * TILE));
				if(hypot(pos.X() - nearestX, pos.Y() - nearestY) < radius)
					return true;
			}

	// The ship.
	if((pos - landingPad).Length() < SHIP_RADIUS + radius)
		return true;

	// Plants and rocks.
	for(const Prop &prop : props)
	{
		if(!prop.solid)
			continue;
		const double reach = (prop.type == P_TREE ? 6. : prop.size * .8) + radius;
		if(fabs(prop.pos.X() - pos.X()) < reach && fabs(prop.pos.Y() - pos.Y()) < reach
				&& (prop.pos - pos).Length() < reach)
			return true;
	}

	// Other people.
	for(size_t i = 0; i < npcs.size(); ++i)
		if(static_cast<int>(i) != ignoreNpc && (npcs[i].pos - pos).Length() < radius + NPC_RADIUS)
			return true;
	if(ignoreNpc >= 0 && (position - pos).Length() < radius + PLAYER_RADIUS)
		return true;

	return false;
}



void SurfacePanel::MovePlayer(const Point &delta)
{
	const double limit = 3. * TILE;
	Point next = position + Point(delta.X(), 0.);
	if(next.X() > limit && next.X() < WORLD - limit && !Collides(next, PLAYER_RADIUS))
		position = next;
	next = position + Point(0., delta.Y());
	if(next.Y() > limit && next.Y() < WORLD - limit && !Collides(next, PLAYER_RADIUS))
		position = next;
}



void SurfacePanel::Step()
{
	++tick;
	if(toastTimer > 0)
		--toastTimer;

	if(talking < 0)
	{
		Command command;
		command.ReadKeyboard();
		const auto *keys = SDL_GetKeyboardState(nullptr);
		double dx = 0.;
		double dy = 0.;
		if(command.Has(Command::LEFT) || keys[SDL_SCANCODE_A])
			dx -= 1.;
		if(command.Has(Command::RIGHT) || keys[SDL_SCANCODE_D])
			dx += 1.;
		if(command.Has(Command::FORWARD) || keys[SDL_SCANCODE_W])
			dy -= 1.;
		if(command.Has(Command::BACK) || keys[SDL_SCANCODE_S])
			dy += 1.;

		moving = (dx != 0. || dy != 0.);
		if(moving)
		{
			const double length = hypot(dx, dy);
			const double speed = Modifier() > 1 ? 4.4 : 2.6;
			MovePlayer(Point(dx / length, dy / length) * speed);
			if(dx != 0.)
				facing = dx > 0. ? 1 : -1;
		}
		CollectShards();
	}
	else
		moving = false;

	StepNpcs();
}



void SurfacePanel::StepNpcs()
{
	for(size_t i = 0; i < npcs.size(); ++i)
	{
		Npc &npc = npcs[i];
		npc.moving = false;
		const Point toPlayer = position - npc.pos;
		if(static_cast<int>(i) == talking || (npc.stationary && toPlayer.Length() < 110.))
		{
			if(fabs(toPlayer.X()) > 4.)
				npc.facing = toPlayer.X() > 0. ? 1 : -1;
			continue;
		}
		if(npc.stationary)
			continue;

		if(npc.wait > 0)
		{
			--npc.wait;
			continue;
		}
		const Point toTarget = npc.target - npc.pos;
		if(toTarget.Length() < 4.)
		{
			npc.wait = 60 + runtimeRng() % 200;
			const double angle = Rand01(runtimeRng()) * 2. * PI;
			const double dist = 30. + Rand01(runtimeRng()) * 4.5 * TILE;
			const Point candidate = npc.home + Point(cos(angle), sin(angle)) * dist;
			if(!Collides(candidate, NPC_RADIUS, static_cast<int>(i)))
				npc.target = candidate;
			continue;
		}

		const Point step = toTarget.Unit() * .7;
		bool moved = false;
		for(const Point &attempt : {step, Point(step.X(), 0.) * 1.4, Point(0., step.Y()) * 1.4})
			if(!moved && (attempt.X() != 0. || attempt.Y() != 0.)
					&& !Collides(npc.pos + attempt, NPC_RADIUS, static_cast<int>(i)))
			{
				npc.pos += attempt;
				moved = true;
				if(fabs(attempt.X()) > .01)
					npc.facing = attempt.X() > 0. ? 1 : -1;
			}
		npc.moving = moved;
		if(!moved)
		{
			npc.wait = 30;
			npc.target = npc.pos;
		}
	}
}



void SurfacePanel::CollectShards()
{
	for(Prop &prop : props)
		if(prop.type == P_SHARD && !prop.taken && (prop.pos - position).Length() < 20.)
		{
			prop.taken = true;
			++shards;
			Toast("Collected a glowing shard (" + to_string(shards) + ").");
			UI::PlaySound(UI::UISound::SOFT);
		}
}



// ---------------------------------------------------------------------------------------------------------------------
// Interaction.
// ---------------------------------------------------------------------------------------------------------------------

int SurfacePanel::NearestNpc(double range) const
{
	int best = -1;
	double bestDist = range;
	for(size_t i = 0; i < npcs.size(); ++i)
	{
		const double dist = (npcs[i].pos - position).Length();
		if(dist < bestDist)
		{
			bestDist = dist;
			best = static_cast<int>(i);
		}
	}
	return best;
}



int SurfacePanel::FindTarget(int &index) const
{
	index = -1;
	const int npc = NearestNpc(TALK_RANGE);
	if(npc >= 0)
	{
		index = npc;
		return T_NPC;
	}
	for(size_t i = 0; i < props.size(); ++i)
		if(props[i].type == P_CACHE && !props[i].taken && (props[i].pos - position).Length() < 46.)
		{
			index = static_cast<int>(i);
			return T_CACHE;
		}
	if((position - landingPad).Length() < SHIP_RADIUS + 60.)
		return T_SHIP;
	return T_NONE;
}



void SurfacePanel::Toast(const string &text)
{
	toast = text;
	toastTimer = 200;
}



void SurfacePanel::Leave()
{
	if(shards > 0)
		Messages::Add({"You return to your ship carrying " + to_string(shards)
			+ " unsold glowing shard" + (shards == 1 ? "" : "s") + ".",
			GameData::MessageCategories().Get("normal")});
	GetUI().Pop(this);
}



string SurfacePanel::Expand(const string &text, const Npc &npc) const
{
	string result = text;
	Replace(result, "{PLAYER}", player.FirstName().empty() ? string("traveler") : player.FirstName());
	Replace(result, "{PLANET}", planet ? planet->DisplayName() : string("this world"));
	const System *system = planet ? planet->GetSystem() : nullptr;
	Replace(result, "{SYSTEM}", system ? system->DisplayName() : string("this system"));
	const Government *government = planet ? planet->GetGovernment() : nullptr;
	Replace(result, "{GOV}", government ? government->DisplayName() : string("Nobody"));
	Replace(result, "{NAME}", npc.name);
	Replace(result, "{SPECIES}", SPECIES_NAMES[npc.species]);
	return result;
}



void SurfacePanel::SetSpeech(const string &text)
{
	speech = talking >= 0 ? Expand(text, npcs[talking]) : text;
}



void SurfacePanel::OpenDialogue(int npcIndex)
{
	talking = npcIndex;
	Npc &npc = npcs[npcIndex];
	npc.facing = position.X() > npc.pos.X() ? 1 : -1;

	if(npc.met == 0)
	{
		const auto &lines = Greetings()[npc.personality];
		SetSpeech(lines[npc.salt % lines.size()]);
	}
	else
		SetSpeech(RETURNING[(npc.salt + npc.met) % 3]);
	++npc.met;
	BuildOptions();
	UI::PlaySound(UI::UISound::SOFT);
}



void SurfacePanel::BuildOptions()
{
	options.clear();
	if(talking < 0)
		return;
	const Npc &npc = npcs[talking];

	options.push_back({"Ask about this place", A_PLANET});
	options.push_back({"Ask for rumors", A_RUMOR});
	options.push_back({"Ask who they are", A_SELF});
	switch(npc.role)
	{
	case COLLECTOR:
		options.push_back({"Sell shards (" + to_string(shards) + " carried)", A_SELL});
		break;
	case MERCHANT:
	{
		const string item = Expand(SOUVENIRS[(npc.salt + souvenirs.size()) % 8], npc);
		const int64_t cost = 150 + (npc.salt % 45) * 10 + 60 * souvenirs.size();
		options.push_back({"Buy a " + item + " (" + Format::CreditString(cost) + ")", A_BUY});
		break;
	}
	case ELDER:
		if(!cacheKnown)
			options.push_back({npc.friendship < 0 ? "Give 100 credits as thanks" : "Ask about old legends",
				npc.friendship < 0 ? A_GIFT : A_TREASURE});
		break;
	case SCOUT:
		if(!shardsRevealed)
			options.push_back({"Ask where shards grow", A_SHARDS});
		break;
	default:
		options.push_back({"Make small talk", A_CHAT});
		break;
	}
	options.push_back({"Say goodbye", A_BYE});
}



void SurfacePanel::ChooseOption(int index)
{
	if(talking < 0 || index < 0 || index >= static_cast<int>(options.size()))
		return;
	Npc &npc = npcs[talking];
	const int action = options[index].action;
	const Biome &b = Biomes()[biome];
	UI::PlaySound(UI::UISound::SOFT);

	switch(action)
	{
	case A_BYE:
		talking = -1;
		options.clear();
		return;
	case A_PLANET:
		SetSpeech("This is {PLANET}, in the {SYSTEM} system. {GOV} keeps the peace here. "
			+ string(b.flavor));
		break;
	case A_RUMOR:
	{
		const System *system = planet ? planet->GetSystem() : nullptr;
		if(!system || system->Links().empty())
		{
			SetSpeech("I've never been past this sky. All my rumors are local, and boring.");
			break;
		}
		auto it = system->Links().begin();
		advance(it, runtimeRng() % system->Links().size());
		static const char *const RUMORS[] = {
			"Travelers from {OTHER} say the stars look different there.",
			"I heard the markets in {OTHER} pay double for glowing shards.",
			"A ship went missing near {OTHER}. Nobody here likes to talk about it.",
			"They say {OTHER} has a sunset you can hear."};
		string rumor = RUMORS[runtimeRng() % 4];
		Replace(rumor, "{OTHER}", (*it)->DisplayName());
		SetSpeech(rumor);
		break;
	}
	case A_SELF:
		SetSpeech("I am {NAME}, a {SPECIES}: " + string(SPECIES_BLURBS[npc.species]) + ". Most days I am "
			+ PERSONALITIES[npc.personality] + ", or so I'm told.");
		break;
	case A_CHAT:
		SetSpeech(CHATTER[runtimeRng() % 8]);
		break;
	case A_SELL:
		if(shards <= 0)
			SetSpeech("Your hands are empty, {PLAYER}. Look for glowing crystals out in the wilds. "
				"They shine brightest at night.");
		else
		{
			int64_t total = 0;
			for(int i = 0; i < shards; ++i)
				total += 140 + runtimeRng() % 100;
			player.Accounts().AddCredits(total);
			earned += total;
			SetSpeech("Beautiful! " + to_string(shards) + " shard" + (shards == 1 ? "" : "s")
				+ " for " + Format::CreditString(total) + ". Pleasure doing business.");
			Messages::Add({"You sold " + to_string(shards) + " glowing shard" + (shards == 1 ? "" : "s") + " on "
				+ (planet ? planet->DisplayName() : string("a distant world")) + " for "
				+ Format::CreditString(total) + ".", GameData::MessageCategories().Get("normal")});
			shards = 0;
			Toast("Sold shards for " + Format::CreditString(total) + ".");
		}
		break;
	case A_BUY:
	{
		const string item = Expand(SOUVENIRS[(npc.salt + souvenirs.size()) % 8], npc);
		const int64_t cost = 150 + (npc.salt % 45) * 10 + 60 * souvenirs.size();
		if(player.Accounts().Credits() < cost)
			SetSpeech("Come back with more credits, friend. I can't give these away.");
		else
		{
			player.Accounts().AddCredits(-cost);
			souvenirs.push_back(item);
			SetSpeech("A fine choice. May it remind you of {PLANET}.");
			Toast("Bought a " + item + ".");
		}
		break;
	}
	case A_TREASURE:
		npc.friendship = -1;
		SetSpeech("Legends are not handed out like bread, {PLAYER}. A small offering of 100 credits "
			"would show respect.");
		break;
	case A_GIFT:
		if(player.Accounts().Credits() < 100)
			SetSpeech("You haven't the credits? No matter. Another time.");
		else
		{
			player.Accounts().AddCredits(-100);
			npc.friendship = 1;
			cacheKnown = true;
			SetSpeech("Thank you. Listen closely: those who came before buried something far from here, "
				"ringed by four old pillars. I have marked it for you.");
			Toast("A hidden cache has been marked on your map.");
		}
		break;
	case A_SHARDS:
		shardsRevealed = true;
		SetSpeech("Glowing shards? I track them for sport. Here, I'll show you where they grow.");
		Toast("Shard locations marked on your map.");
		break;
	default:
		break;
	}
	BuildOptions();
}



void SurfacePanel::Interact()
{
	int index = -1;
	switch(FindTarget(index))
	{
	case T_NPC:
		OpenDialogue(index);
		break;
	case T_CACHE:
	{
		props[index].taken = true;
		cacheOpened = true;
		const int64_t reward = 400 + runtimeRng() % 1800;
		player.Accounts().AddCredits(reward);
		earned += reward;
		Toast("You dig up an old cache containing " + Format::CreditString(reward) + "!");
		Messages::Add({"You found a buried cache on " + (planet ? planet->DisplayName() : string("a distant world"))
			+ " worth " + Format::CreditString(reward) + ".", GameData::MessageCategories().Get("normal")});
		UI::PlaySound(UI::UISound::NORMAL);
		break;
	}
	case T_SHIP:
		Leave();
		break;
	default:
		break;
	}
}



bool SurfacePanel::KeyDown(SDL_Keycode key, Uint16 mod, const Command &command, bool isNewPress)
{
	if(key == SDLK_ESCAPE)
	{
		if(talking >= 0)
		{
			talking = -1;
			options.clear();
		}
		else
			Leave();
		return true;
	}

	if(talking >= 0)
	{
		if(key >= '1' && key <= '9')
			ChooseOption(key - '1');
		else if(key == 'e' || key == SDLK_RETURN)
		{
			talking = -1;
			options.clear();
		}
		return true;
	}

	if(key == 'e' || key == SDLK_RETURN || key == SDLK_SPACE)
		Interact();
	return true;
}



bool SurfacePanel::Click(int x, int y, MouseButton button, int clicks)
{
	if(talking < 0)
		return true;
	const double width = min<double>(Screen::Width() - 60, 760.);
	const double left = -width / 2.;
	const Font &font = FontSet::Get(14);
	WrappedText wrap(font);
	wrap.SetWrapWidth(static_cast<int>(width - 40));
	wrap.Wrap(speech);
	const double height = 34. + wrap.Height() + 12. + options.size() * 24. + 14.;
	const double top = Screen::Bottom() - 24. - height;
	const double optionsTop = top + 34. + wrap.Height() + 12.;
	if(x < left || x > left + width)
		return true;
	for(size_t i = 0; i < options.size(); ++i)
		if(y >= optionsTop + i * 24. && y < optionsTop + (i + 1) * 24.)
		{
			ChooseOption(static_cast<int>(i));
			break;
		}
	return true;
}



// ---------------------------------------------------------------------------------------------------------------------
// Drawing.
// ---------------------------------------------------------------------------------------------------------------------

double SurfacePanel::Daylight() const
{
	// A full day lasts three minutes of real time, starting at noon.
	return .5 + .5 * cos(2. * PI * tick / (60. * 180.));
}



void SurfacePanel::Draw()
{
	const Point camera(round(position.X()), round(position.Y()));

	FillShader::Fill(Point(), Point(Screen::Width() + 8., Screen::Height() + 8.), Color(0.f, 0.f, 0.f, 1.f));
	DrawTerrain(camera);
	DrawWorld(camera);

	// Nightfall.
	const double daylight = Daylight();
	const double night = clamp((.45 - daylight) / .45, 0., 1.);
	if(night > 0.)
	{
		const float a = static_cast<float>(night * .6);
		FillShader::Fill(Point(), Point(Screen::Width() + 8., Screen::Height() + 8.),
			Color(0.f, .01f * a / .6f, .05f * a / .6f, a));
		// Shards and the cache glow in the dark.
		for(const Prop &prop : props)
		{
			if(prop.taken || (prop.type != P_SHARD && prop.type != P_CACHE))
				continue;
			const Point at = prop.pos - camera;
			if(fabs(at.X()) > Screen::Width() / 2. + 30. || fabs(at.Y()) > Screen::Height() / 2. + 30.)
				continue;
			const float g = static_cast<float>(night) * (.35f + .1f * sin(tick * .08f + prop.variant));
			if(prop.type == P_SHARD)
				RingShader::Draw(at, 26.f, 0.f, Color(.05f * g, .35f * g, .45f * g, 0.f));
			else if(cacheKnown)
				RingShader::Draw(at, 30.f, 0.f, Color(.45f * g, .35f * g, .05f * g, 0.f));
		}
	}

	DrawHud();
	DrawMinimap();
	if(talking >= 0)
		DrawDialogue();
}



void SurfacePanel::DrawTerrain(const Point &camera) const
{
	const Biome &b = Biomes()[biome];
	const double w = Screen::Width();
	const double h = Screen::Height();
	const int x0 = max(0, static_cast<int>(floor((camera.X() - w / 2.) / TILE)));
	const int x1 = min(MAP - 1, static_cast<int>(floor((camera.X() + w / 2.) / TILE)));
	const int y0 = max(0, static_cast<int>(floor((camera.Y() - h / 2.) / TILE)));
	const int y1 = min(MAP - 1, static_cast<int>(floor((camera.Y() + h / 2.) / TILE)));
	const double time = tick / 60.;

	for(int y = y0; y <= y1; ++y)
		for(int x = x0; x <= x1; ++x)
		{
			const int i = y * MAP + x;
			const uint8_t t = tiles[i];
			const Point center(x * TILE + TILE / 2 - camera.X(), y * TILE + TILE / 2 - camera.Y());
			float jitter = (shade[i] / 255.f - .5f) * .07f;

			Color color = b.tile[t];
			if(t == DEEP || t == SHALLOW)
				jitter += static_cast<float>(sin(time * 1.4 + x * .7 + y * .45)) * (biome == VOLCANIC ? .07f : .025f);
			else if(t == ROOF && building[i] > 0)
			{
				const uint32_t packed = roofColors[building[i] - 1];
				color = Color(((packed >> 16) & 0xFF) / 255.f, ((packed >> 8) & 0xFF) / 255.f, (packed & 0xFF) / 255.f);
				jitter *= .5f;
			}
			FillShader::Fill(center, Point(TILE, TILE), Shift(color, jitter));

			// Roof trim and doors.
			if(t == ROOF && building[i] > 0)
			{
				const Color trim = Scale(color, .62f);
				const int id = building[i];
				if(x == 0 || building[i - 1] != id)
					FillShader::Fill(center + Point(-TILE / 2 + 2, 0), Point(4, TILE), trim);
				if(x == MAP - 1 || building[i + 1] != id)
					FillShader::Fill(center + Point(TILE / 2 - 2, 0), Point(4, TILE), trim);
				if(y == 0 || building[i - MAP] != id)
					FillShader::Fill(center + Point(0, -TILE / 2 + 2), Point(TILE, 4), trim);
				if(y == MAP - 1 || building[i + MAP] != id)
					FillShader::Fill(center + Point(0, TILE / 2 - 2), Point(TILE, 4), trim);
			}
			else if(t == DOOR)
				FillShader::Fill(center, Point(TILE * .6, TILE * .6), Shift(b.tile[DOOR], .06f));
			else if(t == PAD)
			{
				// Landing pad markings.
				if(((x + y) & 1) == 0)
					FillShader::Fill(center, Point(TILE - 6, TILE - 6), Shift(color, .03f));
			}
		}
}



void SurfacePanel::DrawBeing(const Point &p, const Npc *npc) const
{
	const double t = tick;
	const bool moving = npc ? npc->moving : this->moving;
	const int face = npc ? npc->facing : facing;
	const float swing = moving ? static_cast<float>(sin(t * .32 + (npc ? npc->phase : 0.))) * 3.f : 0.f;

	RingShader::Draw(p + Point(0., 1.), 9.f, 0.f, Color(0.f, 0.f, 0.f, .28f));

	if(!npc)
	{
		// The player, in a spacer's suit.
		const Color suit(.88f, .88f, .92f);
		const Color trim(.92f, .52f, .12f);
		FillShader::Fill(p + Point(-3., -4.5 + swing * .4), Point(4., 9.), Color(.2f, .24f, .4f));
		FillShader::Fill(p + Point(3., -4.5 - swing * .4), Point(4., 9.), Color(.2f, .24f, .4f));
		FillShader::Fill(p + Point(-face * 7., -17.), Point(4., 11.), trim);
		FillShader::Fill(p + Point(0., -16.5), Point(13., 15.), suit);
		FillShader::Fill(p + Point(0., -12.), Point(13., 3.), trim);
		RingShader::Draw(p + Point(0., -29.5), 7.f, 0.f, suit);
		FillShader::Fill(p + Point(face * 2.5, -29.5), Point(8., 4.5), Color(.35f, .78f, 1.f));
		return;
	}

	const Color a = Hsv(npc->hue, .5f, .92f);
	const Color bcol = Hsv(npc->hue + .06f, .65f, .55f);
	const Color eye(1.f, 1.f, 1.f);
	const Color pupil(.05f, .05f, .08f);
	const double bob = sin(t * .08 + npc->phase);
	const double f = face;

	switch(npc->species)
	{
	case ZERRIK:
		FillShader::Fill(p + Point(-3., -6. + swing * .5), Point(4., 12.), bcol);
		FillShader::Fill(p + Point(3., -6. - swing * .5), Point(4., 12.), bcol);
		FillShader::Fill(p + Point(0., -19.), Point(13., 17.), a);
		FillShader::Fill(p + Point(-f * 8., -19. + swing * .3), Point(3., 13.), bcol);
		RingShader::Draw(p + Point(0., -33.), 6.5f, 0.f, Shift(a, .06f));
		FillShader::Fill(p + Point(0., -41.), Point(3., 6.), bcol);
		RingShader::Draw(p + Point(f * 1. - 2.5, -33.), 2.2f, 0.f, eye);
		RingShader::Draw(p + Point(f * 1. + 2.5, -33.), 2.2f, 0.f, eye);
		RingShader::Draw(p + Point(f * 2. - 2.5, -33.), 1.1f, 0.f, pupil);
		RingShader::Draw(p + Point(f * 2. + 2.5, -33.), 1.1f, 0.f, pupil);
		break;
	case GLORP:
		RingShader::Draw(p + Point(0., -11. + bob * 1.5), 13.f, 0.f, a);
		RingShader::Draw(p + Point(0., -6. + bob * 1.5), 11.f, 0.f, bcol);
		RingShader::Draw(p + Point(-3., -14. + bob * 1.5), 7.f, 0.f, Shift(a, .08f));
		for(int k = -1; k <= 1; ++k)
		{
			const double sway = sin(t * .12 + k + npc->phase) * 2.;
			FillShader::Fill(p + Point(k * 6. + sway * .5, -28. + bob), Point(1.6, 9.), bcol);
			RingShader::Draw(p + Point(k * 6. + sway, -33. + bob), 3.f, 0.f, eye);
			RingShader::Draw(p + Point(k * 6. + sway + f, -33. + bob), 1.4f, 0.f, pupil);
		}
		break;
	case SKREE:
		for(int k = -1; k <= 1; ++k)
		{
			const float s = (k & 1) ? swing : -swing;
			FillShader::Fill(p + Point(k * 5., -3. + s * .3), Point(1.6, 8.), bcol);
		}
		RingShader::Draw(p + Point(-f * 6., -10.), 7.f, 0.f, a);
		RingShader::Draw(p + Point(f * 3., -12.), 5.f, 0.f, bcol);
		RingShader::Draw(p + Point(f * 9., -15.), 4.5f, 0.f, a);
		FillShader::Fill(p + Point(f * 10., -22.), Point(1.5, 8.), bcol);
		FillShader::Fill(p + Point(f * 13., -21.), Point(1.5, 7.), bcol);
		RingShader::Draw(p + Point(f * 11., -16.), 1.8f, 0.f, Color(.95f, .15f, .1f));
		break;
	case QUARTZAN:
	{
		const double hover = bob * 1.2;
		FillShader::Fill(p + Point(0., -6. + hover), Point(18., 12.), Scale(a, .7f));
		FillShader::Fill(p + Point(0., -18. + hover), Point(14., 14.), a);
		FillShader::Fill(p + Point(0., -29. + hover), Point(8., 10.), Shift(a, .1f));
		FillShader::Fill(p + Point(-3., -20. + hover), Point(3., 12.), Shift(a, .18f));
		FillShader::Fill(p + Point(0., -36. + hover), Point(3., 5.), Shift(a, .2f));
		RingShader::Draw(p + Point(f * 1., -18. + hover), 3.f, 0.f, Color(.5f, .85f, 1.f, 0.f));
		break;
	}
	case OOLOO:
		for(int k = 0; k < 4; ++k)
			for(int j = 0; j < 4; ++j)
				RingShader::Draw(p + Point(-9. + k * 6. + sin(t * .15 + k + j * .8 + npc->phase) * 2.2,
					-9. + j * 3.), static_cast<float>(3.4 - j * .5), 0.f, bcol);
		RingShader::Draw(p + Point(0., -22. + bob), 11.f, 0.f, a);
		RingShader::Draw(p + Point(f * 3., -22. + bob), 5.f, 0.f, eye);
		RingShader::Draw(p + Point(f * 4.5, -22. + bob), 2.5f, 0.f, pupil);
		break;
	case WISP:
	default:
	{
		const Point core = p + Point(0., -24. + bob * 3.);
		for(int k = 3; k >= 1; --k)
			RingShader::Draw(core + Point(-f * k * 4., k * 3.), static_cast<float>(5. - k), 0.f,
				Color(.12f * (4 - k), .30f * (4 - k) * .5f, .35f * (4 - k) * .5f, 0.f));
		RingShader::Draw(core, 9.f, 0.f, Color(.10f, .28f, .34f, 0.f));
		RingShader::Draw(core, 6.f, 0.f, Color(.45f, .75f, .85f, 0.f));
		RingShader::Draw(core, 14.f, 1.5f, 1.f, Color(.12f, .24f, .30f, 0.f));
		break;
	}
	}
}



void SurfacePanel::DrawWorld(const Point &camera) const
{
	const Biome &b = Biomes()[biome];
	const double hw = Screen::Width() / 2. + 60.;
	const double hh = Screen::Height() / 2. + 80.;

	// The ship sits on the pad under everything else.
	{
		const Point at = landingPad - camera;
		RingShader::Draw(at + Point(10., 12.), static_cast<float>(SHIP_RADIUS + 14.), 0.f, Color(0.f, 0.f, 0.f, .25f));
		const Ship *flagship = player.Flagship();
		const Sprite *sprite = flagship ? flagship->GetSprite() : nullptr;
		if(sprite && sprite->Width() > 0.f)
		{
			const float zoom = min(1.f, static_cast<float>(2. * SHIP_RADIUS / max(sprite->Width(), sprite->Height())));
			SpriteShader::Draw(sprite, at, zoom, flagship->GetSwizzle());
		}
		else
			RingShader::Draw(at, static_cast<float>(SHIP_RADIUS * .6), 0.f, Color(.5f, .5f, .55f));
	}

	// Everything that stands on the ground is drawn back to front.
	struct Item {
		double y;
		int kind;
		int index;
	};
	vector<Item> items;
	for(size_t i = 0; i < props.size(); ++i)
	{
		const Prop &prop = props[i];
		if(prop.taken && prop.type != P_CACHE)
			continue;
		const Point at = prop.pos - camera;
		if(fabs(at.X()) < hw && fabs(at.Y()) < hh)
			items.push_back({prop.pos.Y(), 0, static_cast<int>(i)});
	}
	for(size_t i = 0; i < npcs.size(); ++i)
	{
		const Point at = npcs[i].pos - camera;
		if(fabs(at.X()) < hw && fabs(at.Y()) < hh)
			items.push_back({npcs[i].pos.Y(), 1, static_cast<int>(i)});
	}
	items.push_back({position.Y(), 2, 0});
	sort(items.begin(), items.end(), [](const Item &x, const Item &y) { return x.y < y.y; });

	const double time = tick;
	for(const Item &item : items)
	{
		if(item.kind == 1)
		{
			DrawBeing(npcs[item.index].pos - camera, &npcs[item.index]);
			continue;
		}
		if(item.kind == 2)
		{
			DrawBeing(position - camera, nullptr);
			continue;
		}

		const Prop &prop = props[item.index];
		const Point p = prop.pos - camera;
		const float s = prop.size;
		switch(prop.type)
		{
		case P_TREE:
			RingShader::Draw(p + Point(0., 2.), s * .8f, 0.f, Color(0.f, 0.f, 0.f, .22f));
			switch(b.plantShape)
			{
			case 1: // Cactus.
				FillShader::Fill(p + Point(0., -s), Point(6., s * 2.), b.plant);
				FillShader::Fill(p + Point(-6., -s * .9), Point(5., 4.), b.plant);
				FillShader::Fill(p + Point(-8., -s * 1.3), Point(4., s * .7), b.plant);
				FillShader::Fill(p + Point(6., -s * .6), Point(5., 4.), b.plant);
				FillShader::Fill(p + Point(8., -s * 1.0), Point(4., s * .7), b.plant);
				FillShader::Fill(p + Point(0., -s * 2.), Point(3., 3.), b.plant2);
				break;
			case 2: // Spruce.
				FillShader::Fill(p + Point(0., -3.), Point(4., 8.), b.trunk);
				FillShader::Fill(p + Point(0., -s * .6), Point(s * 1.5, s * .55), b.plant);
				FillShader::Fill(p + Point(0., -s * 1.1), Point(s * 1.1, s * .55), Shift(b.plant, .04f));
				FillShader::Fill(p + Point(0., -s * 1.6), Point(s * .6, s * .55), b.plant2);
				break;
			case 3: // Glowing mushroom.
				FillShader::Fill(p + Point(0., -s * .5), Point(5., s), Color(.75f, .75f, .85f));
				RingShader::Draw(p + Point(0., -s * 1.2), s * 1.1f, 0.f, b.plant);
				RingShader::Draw(p + Point(-s * .3, -s * 1.4), s * .35f, 0.f, b.plant2);
				RingShader::Draw(p + Point(0., -s * 1.2), s * 1.9f, 0.f,
					Color(.02f, .08f, .07f + .02f * static_cast<float>(sin(time * .05 + prop.variant)), 0.f));
				break;
			case 4: // Charred stump with a glowing ember.
				FillShader::Fill(p + Point(0., -s * .7), Point(7., s * 1.4), b.plant);
				FillShader::Fill(p + Point(-4., -s * 1.1), Point(3., s * .8), b.plant);
				RingShader::Draw(p + Point(1., -s * 1.4), 2.4f, 0.f, Color(.35f, .1f, 0.f, 0.f));
				break;
			default: // Round broadleaf tree.
				FillShader::Fill(p + Point(0., -4.), Point(5., 10.), b.trunk);
				RingShader::Draw(p + Point(0., -s - 4.), s, 0.f, b.plant);
				RingShader::Draw(p + Point(-s * .25, -s * 1.25 - 4.), s * .6f, 0.f, b.plant2);
				break;
			}
			break;
		case P_SPIKE:
			RingShader::Draw(p + Point(0., -s * .6), s * .7f, 0.f, b.plant2);
			RingShader::Draw(p + Point(s * .5, -s * .3), s * .45f, 0.f, b.plant);
			break;
		case P_ROCK:
			RingShader::Draw(p + Point(1., 2.), s, 0.f, Color(0.f, 0.f, 0.f, .22f));
			RingShader::Draw(p + Point(0., -s * .5), s, 0.f, Scale(b.tile[ROCK], .85f));
			RingShader::Draw(p + Point(-s * .25, -s * .75), s * .55f, 0.f, Shift(b.tile[ROCK], .1f));
			break;
		case P_FLOWER:
			RingShader::Draw(p + Point(0., -3.), 2.4f, 0.f,
				Hsv((prop.variant % 6) / 6.f + .02f, .6f, 1.f));
			break;
		case P_SHARD:
		{
			const float pulse = static_cast<float>(sin(time * .06 + prop.variant)) * .5f + .5f;
			RingShader::Draw(p + Point(0., -5.), 13.f + 3.f * pulse, 0.f, Color(.02f, .08f, .11f, 0.f));
			FillShader::Fill(p + Point(0., -6.), Point(6., 13.), Color(.45f, .88f, 1.f));
			FillShader::Fill(p + Point(-2., -8.), Point(2., 8.), Color(.85f, 1.f, 1.f));
			FillShader::Fill(p + Point(5., -3.), Point(4., 7.), Color(.3f, .7f, .9f));
			break;
		}
		case P_CACHE:
			if(prop.taken)
				RingShader::Draw(p, 9.f, 0.f, Color(.12f, .08f, .05f));
			else
			{
				RingShader::Draw(p + Point(0., -2.), 12.f, 0.f, Color(.42f, .31f, .19f));
				RingShader::Draw(p + Point(-3., -5.), 6.f, 0.f, Color(.55f, .43f, .27f));
				FillShader::Fill(p + Point(4., -6.), Point(5., 3.), Color(.85f, .7f, .2f));
				if(cacheKnown)
					RingShader::Draw(p, static_cast<float>(18. + 4. * sin(time * .1)), 1.5f, 1.f,
						Color(.25f, .2f, .03f, 0.f));
			}
			break;
		case P_PILLAR:
			RingShader::Draw(p + Point(2., 1.), 9.f, 0.f, Color(0.f, 0.f, 0.f, .22f));
			FillShader::Fill(p + Point(0., -12.), Point(10., 26.), Scale(b.tile[ROCK], .9f));
			FillShader::Fill(p + Point(-2., -14.), Point(3., 22.), Shift(b.tile[ROCK], .1f));
			FillShader::Fill(p + Point(0., -26.), Point(13., 4.), Shift(b.tile[ROCK], .05f));
			break;
		default:
			break;
		}
	}

	// Name tags and prompts for anyone close enough to talk to.
	const Font &font = FontSet::Get(14);
	const int near = NearestNpc(TALK_RANGE);
	if(near >= 0 && talking < 0)
	{
		const Npc &npc = npcs[near];
		const string label = npc.name + " (" + SPECIES_NAMES[npc.species] + ")";
		const Point at = npc.pos - camera + Point(-font.Width(label) / 2., -62.);
		FillShader::Fill(at + Point(font.Width(label) / 2., 8.), Point(font.Width(label) + 12., 20.),
			Color(0.f, 0.f, 0.f, .6f));
		font.Draw(label, at, *GameData::Colors().Get("bright"));
	}
}



void SurfacePanel::DrawHud() const
{
	const Font &font = FontSet::Get(14);
	const Font &big = FontSet::Get(18);
	const Color &bright = *GameData::Colors().Get("bright");
	const Color &medium = *GameData::Colors().Get("medium");
	const Color &dim = *GameData::Colors().Get("dim");
	const Biome &b = Biomes()[biome];

	// Information panel in the corner.
	const Point corner = Screen::TopLeft() + Point(16., 16.);
	FillShader::Fill(corner + Point(130., 52.), Point(260., 104.), Color(0.f, 0.f, 0.f, .6f));
	big.Draw(planet ? planet->DisplayName() : string("Unknown world"), corner + Point(10., 8.), bright);
	font.Draw(b.name, corner + Point(10., 32.), medium);
	font.Draw("Credits: " + Format::CreditString(player.Accounts().Credits()), corner + Point(10., 52.), bright);
	font.Draw("Shards: " + to_string(shards) + "    Souvenirs: " + to_string(souvenirs.size()),
		corner + Point(10., 72.), medium);

	// Where the cache is, once somebody has told you.
	if(cacheKnown && !cacheOpened)
		for(const Prop &prop : props)
			if(prop.type == P_CACHE && !prop.taken)
			{
				const Point d = prop.pos - position;
				const string text = "Hidden cache: " + to_string(static_cast<int>(d.Length() / 10.)) + " m " + Direction(d);
				FillShader::Fill(corner + Point(130., 124.), Point(260., 24.), Color(0.f, 0.f, 0.f, .5f));
				font.Draw(text, corner + Point(10., 116.), Color(.95f, .8f, .3f));
			}

	// Prompt for whatever you're standing next to.
	int index = -1;
	string prompt;
	switch(talking < 0 ? FindTarget(index) : T_NONE)
	{
	case T_NPC:
		prompt = "[E] Talk to " + npcs[index].name;
		break;
	case T_CACHE:
		prompt = "[E] Dig up the buried cache";
		break;
	case T_SHIP:
		prompt = "[E] Return to your ship";
		break;
	default:
		break;
	}
	if(!prompt.empty())
	{
		const double w = font.Width(prompt) + 24.;
		FillShader::Fill(Point(0., Screen::Bottom() - 70.), Point(w, 28.), Color(0.f, 0.f, 0.f, .7f));
		font.Draw(prompt, Point(-w / 2. + 12., Screen::Bottom() - 77.), bright);
	}

	if(talking < 0)
	{
		const string hint = "Arrows/WASD: walk    Shift: run    E: interact    Esc: back to ship";
		font.Draw(hint, Point(-font.Width(hint) / 2., Screen::Bottom() - 30.), dim);
	}

	if(toastTimer > 0)
	{
		const float alpha = min(1.f, toastTimer / 40.f);
		const double w = font.Width(toast) + 28.;
		FillShader::Fill(Point(0., Screen::Top() + 40.), Point(w, 30.), Color(0.f, 0.f, 0.f, .65f * alpha));
		font.Draw(toast, Point(-w / 2. + 14., Screen::Top() + 32.), bright.Transparent(alpha));
	}
}



void SurfacePanel::DrawMinimap() const
{
	const Biome &b = Biomes()[biome];
	constexpr int CELLS = 32;
	constexpr int CELL_PIXELS = 5;
	constexpr double SIZE = CELLS * CELL_PIXELS;
	const Point topLeft = Screen::TopRight() + Point(-SIZE - 16., 16.);
	FillShader::Fill(topLeft + Point(SIZE / 2., SIZE / 2.), Point(SIZE + 6., SIZE + 6.), Color(0.f, 0.f, 0.f, .7f));

	const int step = MAP / CELLS;
	for(int cy = 0; cy < CELLS; ++cy)
		for(int cx = 0; cx < CELLS; ++cx)
		{
			const uint8_t t = tiles[(cy * step + step / 2) * MAP + cx * step + step / 2];
			FillShader::Fill(topLeft + Point((cx + .5) * CELL_PIXELS, (cy + .5) * CELL_PIXELS),
				Point(CELL_PIXELS, CELL_PIXELS), Scale(b.tile[t], .8f));
		}

	const double scale = SIZE / WORLD;
	auto blip = [&](const Point &world, float radius, const Color &color)
	{
		RingShader::Draw(topLeft + world * scale, radius, 0.f, color);
	};
	blip(landingPad, 3.f, Color(.3f, 1.f, .4f));
	for(const Npc &npc : npcs)
		blip(npc.pos, 1.4f, Color(1.f, .7f, .3f));
	if(shardsRevealed)
		for(const Prop &prop : props)
			if(prop.type == P_SHARD && !prop.taken)
				blip(prop.pos, 1.3f, Color(.4f, .9f, 1.f));
	if(cacheKnown && !cacheOpened)
		for(const Prop &prop : props)
			if(prop.type == P_CACHE && !prop.taken)
				blip(prop.pos, static_cast<float>(3. + sin(tick * .1)), Color(1.f, .85f, .2f));
	blip(position, 2.6f, Color(1.f, 1.f, 1.f));
}



void SurfacePanel::DrawDialogue() const
{
	const Npc &npc = npcs[talking];
	const Font &font = FontSet::Get(14);
	const Font &big = FontSet::Get(18);
	const Color &bright = *GameData::Colors().Get("bright");
	const Color &medium = *GameData::Colors().Get("medium");

	const double width = min<double>(Screen::Width() - 60, 760.);
	const double left = -width / 2.;
	WrappedText wrap(font);
	wrap.SetWrapWidth(static_cast<int>(width - 40));
	wrap.Wrap(speech);
	const double height = 34. + wrap.Height() + 12. + options.size() * 24. + 14.;
	const double top = Screen::Bottom() - 24. - height;

	FillShader::Fill(Point(0., top + height / 2.), Point(width + 4., height + 4.), Color(.35f, .38f, .45f));
	FillShader::Fill(Point(0., top + height / 2.), Point(width, height), Color(.04f, .05f, .07f));

	const Color nameColor = Hsv(npc.hue, .45f, 1.f);
	big.Draw(npc.name, Point(left + 20., top + 8.), nameColor);
	const string subtitle = string(SPECIES_NAMES[npc.species]) + ", " + PERSONALITIES[npc.personality]
		+ " " + ROLE_NAMES[npc.role];
	font.Draw(subtitle, Point(left + 40. + big.Width(npc.name), top + 11.), medium);
	wrap.Draw(Point(left + 20., top + 34.), bright);

	const double optionsTop = top + 34. + wrap.Height() + 12.;
	for(size_t i = 0; i < options.size(); ++i)
		font.Draw("[" + to_string(i + 1) + "] " + options[i].label,
			Point(left + 28., optionsTop + i * 24. + 4.), options[i].action == A_BYE ? medium : bright);
}
