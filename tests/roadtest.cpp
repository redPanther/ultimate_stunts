/*
Road signs and the help in corners, for human players.

usage: roadtest --conf=FILE signs TRACK...
       roadtest --conf=FILE help CAR TRACK...    a careless driver, with and without help
       roadtest --conf=FILE steer CAR TRACK...   the help doesn't take the steering wheel away
*/
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "car.h"
#include "carinput.h"
#include "codriver.h"
#include "drivingaid.h"
#include "headlessgame.h"
#include "roadsigns.h"
#include "tilemodel.h"
#include "usmisc.h"

static int failures = 0;
static int allTunnel = 0, allOpen = 0, allWrongRain = 0; //places on the road, and those with rain in a tunnel
static int allCrests = 0, allWarned = 0; //corners at a crest, and those with a warning

static void check(bool ok, const char *what)
{
	if(ok) return;
	fprintf(stderr, "FAIL %s\n", what);
	failures++;
}

//Somebody with a keyboard: always full gas, and the steering wheel is either straight or fully turned
class CCarelessPlayer : public CPlayer
{
public:
	explicit CCarelessPlayer(CDrivingAid::eMode mode) : m_Aid(mode) {}

	bool update() override
	{
		const CCar *car = (const CCar *)theWorld->getMovingObject(m_MovingObjectId);
		CCarInput *input = (CCarInput *)car->m_InputData;
		if(m_Line.empty())
		{
			m_Line.create(m_Route);
			m_Line.planSpeed(*car, [](unsigned int)
				{ return 0.9; });
		}
		m_Line.updatePosition(m_LinePos, car->m_Position);
		CVector target = m_Line[m_Line.getAhead(m_LinePos, 8.0 + 0.4 * car->m_Velocity.abs())].pos;
		CVector diff = target - car->m_Position;
		float angle = atan2f(diff.dotProduct(car->m_OrientationMatrix * CVector(1, 0, 0)),
			diff.dotProduct(car->m_OrientationMatrix * CVector(0, 0, -1)));

		//Changes the keys after a reaction time
		if(theWorld->m_LastTime > m_NextTime)
		{
			m_NextTime = theWorld->m_LastTime + 0.12;
			m_Key = fabsf(angle) < 0.06 ? 0.0 : (angle > 0.0 ? 1.0 : -1.0);
		}
		//Sometimes the player just wants something else
		float key = m_Key;
		if(m_Analog) //a gamepad: a hand moves smoothly
		{
			float wanted = std::max(-1.0f, std::min(1.0f, 2.5f * angle));
			m_Stick += (1.0 - expf(-theWorld->m_Lastdt / 0.12)) * (wanted - m_Stick);
			key = m_Stick;
		}
		if(m_Stubborn && theWorld->m_LastTime > 0.0)
		{
			int second = int(theWorld->m_LastTime);
			if(second % 3 == 2 && theWorld->m_LastTime - second < 0.4) key = second % 2 == 0 ? 1.0 : -1.0;
		}
		bool tooFast = m_Brakes && car->m_Velocity.abs() > m_Line[m_LinePos].speed;
		input->m_Forward = tooFast ? 0.0 : 1.0;
		input->m_Backward = tooFast ? 1.0 : 0.0;
		input->m_Right = key;
		m_Aid.apply(*car, *input);
		measure(key, input->m_Right);
		if(m_Aid.getRoute() == m_Route) m_OnRoute++;
		setAutomaticGear(input->m_Forward, input->m_Backward);

		CVector offset = car->m_Position - m_Line[m_LinePos].pos;
		offset.y = 0.0;
		bool off = offset.abs() > 9.0 && theWorld->m_LastTime > 0.0;
		if(off && !m_Off)
		{
			m_TimesOff++;
			if(getenv("ROADTEST_VERBOSE") != nullptr)
				fprintf(stderr, "     off t=%.1f at %.2f %.2f, line point %d, %.1f m/s (planned %.1f), piece %d, curvature %.4f\n", theWorld->m_LastTime,
					car->m_Position.x / TILESIZE, car->m_Position.z / TILESIZE, m_LinePos, car->m_Velocity.abs(), m_Aid.getSpeed(), m_Line[m_LinePos].piece, m_Line.getCurvature(m_LinePos));
		}
		m_Off = off;
		return true;
	}

	//How the steering wheel feels
	void measure(float key, float steer)
	{
		if(theWorld->m_LastTime < 0.0) return;
		if(fabsf(key) > 0.3)
		{
			m_MinAuthority = std::min(m_MinAuthority, steer / key);
			if(m_Aid.getSteer() * key < 0.0 && fabsf(m_Aid.getSteer()) > 0.25)
				m_MinAgainst = std::min(m_MinAgainst, steer / key);
		}
		float change = steer - m_PreviousSteer;
		bool still = fabsf(key - m_PreviousKey) < 0.1;
		if(still && fabsf(change) > 0.02)
		{
			if(change * m_PreviousChange < 0.0) m_Trembles++;
			m_PreviousChange = change;
		}
		if(still) m_MaxJump = std::max(m_MaxJump, fabsf(change));
		m_PreviousKey = key;
		m_PreviousSteer = steer;
	}

	unsigned int m_Route = 0;
	int m_OnRoute = 0; //frames in which the help knows the way
	bool m_Stubborn = false, m_Analog = false, m_Brakes = false;
	float m_MinAuthority = 1.0; //what is left of a fully turned steering wheel
	float m_MinAgainst = 1.0; //the same, when the help wants the other direction
	int m_Trembles = 0; //changes of direction while the player did nothing
	float m_MaxJump = 0.0; //in one frame
	int m_TimesOff = 0;
	unsigned int m_LinePos = 0;
	CDrivingLine m_Line;

private:
	CDrivingAid m_Aid;
	float m_NextTime = -10.0, m_Key = 0.0, m_Stick = 0.0;
	float m_PreviousKey = 0.0, m_PreviousSteer = 0.0, m_PreviousChange = 0.0;
	bool m_Off = false;
};

static bool load(CHeadlessGame &game, CPlayer &player, const char *car, const char *track)
{
	game.initLocalGame(track);
	CObjectChoice choice;
	choice.m_Filename = car;
	choice.m_PlayerName = "roadtest";
	if(game.addPlayer(&player, choice) && game.readyAndLoad()) return true;
	check(false, "loads the game");
	return false;
}

//Is there a wall in the picture of a sign? Its size is in ultimatestunts/signs.cpp
static bool isInWall(const SRoadSign &s)
{
	const CVector side = 1.25 * s.facing.crossProduct(CVector(0, 1, 0)).normal();
	const std::vector<float> board = {s.height, s.height + 0.8f, s.height + 1.6f, s.height + 2.4f}, sign = {2.3, 3.3, 4.2, 5.0};
	for(float height : s.isChevron() ? board : sign)
	{
		if(!s.isChevron() && height < 3.0 && s.speed == 0) continue;
		const CVector a = s.position + CVector(0, height, 0) - side, b = a + 2.0 * side;
		//Faces can only be seen from one side
		for(const auto &[from, to] : {std::make_pair(a, b), std::make_pair(b, a)})
		{
			const float distance = theWorld->m_Detector.getLineDistance(from, (to - from).normal());
			if(distance >= 0.0 && distance < (to - from).abs()) return true;
		}
	}
	return false;
}

static void testSigns(const char *track)
{
	CHeadlessGame game;
	CCarelessPlayer player(CDrivingAid::eOff);
	if(!load(game, player, "cars/ferrarispider.conf", track)) return;

	std::vector<SRoadSign> signs = createRoadSigns();
	int boards = 0, corners = 0;
	int inWalls = 0;
	bool valid = true, clear = true;
	CDrivingLine line;
	line.create();
	for(const SRoadSign &s : signs)
	{
		if(s.isChevron()) boards++;
		if(s.type <= SRoadSign::eDoubleRight) corners++;
		if(isInWall(s))
		{
			inWalls++;
			fprintf(stderr, "     in a wall: type %d at %.2f %.2f\n", s.type, s.position.x / TILESIZE, s.position.z / TILESIZE);
		}
		valid = valid && std::isfinite(s.position.abs2()) && std::abs(s.facing.abs() - 1.0) < 0.01;
		for(const SLinePoint &p : line)
			if((p.pos - s.position).abs() < 4.0) clear = false;
		if(getenv("ROADTEST_VERBOSE") != nullptr)
			fprintf(stderr, "     type %2d speed %3d height %.1f at %.2f %.2f %.2f\n", s.type, s.speed, s.height, s.position.x / TILESIZE, s.position.y, s.position.z / TILESIZE);
	}
	//A car flies after a crest, so a corner behind it needs a warning with a low speed
	int crests = 0, warned = 0;
	for(unsigned int i = 60; i + 100 < line.size(); i++)
	{
		if(line[i].crest <= 0 || line[i].piece != SLinePoint::eNormal) continue;
		unsigned int corner = i;
		while(corner < i + 5 && fabsf(line.getCurvature(corner)) < 1.0 / 160.0) corner++;
		if(corner == i + 5) continue;
		crests++;
		bool found = false;
		for(const SRoadSign &s : signs)
			for(unsigned int j = i > 90 ? i - 90 : 0; j < i && !found; j++)
				found = s.type <= SRoadSign::eDoubleRight && s.speed <= 70 && (line[j].pos - s.position).abs() < 20.0;
		if(found) warned++;
		else if(getenv("ROADTEST_VERBOSE") != nullptr)
			fprintf(stderr, "     no slow sign before the crest at %.1f %.1f\n", line[i].pos.x / TILESIZE, line[i].pos.z / TILESIZE);
	}
	allCrests += crests;
	allWarned += warned;
	fprintf(stderr, "%-26s %3d signs: %2d for corners, %2d for other things, %3d boards\n", track,
		int(signs.size()), corners, int(signs.size()) - corners - boards, boards);
	//It must not rain in tunnels, but it has to rain on a normal road
	const CTrack *t = theWorld->getTrack();
	for(const SLinePoint &p : line)
	{
		int x = int(p.pos.x / TILESIZE + 0.5), z = int(p.pos.z / TILESIZE + 0.5);
		if(x < 0 || z < 0 || x >= t->m_L || z >= t->m_W) continue;
		bool tunnel = false, open = false;
		int models = 0;
		for(int h = 0; h < t->m_H; h++)
		{
			const STile &tile = t->m_Track[h + t->m_H * (z + t->m_W * x)];
			if(tile.m_Model == 0) continue;
			models++;
			if(fabsf(tile.m_Z * VERTSIZE - p.pos.y) > 1.0) continue;
			CString name = theWorld->getTileModel(tile.m_Model)->getFilename();
			if(name.inStr("tunnelhoriz") >= 0) tunnel = true;
			if(name.inStr("tiles/horiz.conf") >= 0) open = true;
		}
		if(models != 1 || (!tunnel && !open)) continue;
		if(fabsf(p.pos.x / TILESIZE - x) > 0.45 || fabsf(p.pos.z / TILESIZE - z) > 0.45) continue; //next to other tiles
		bool dry = theWorld->m_Detector.getRoofHeight(p.pos.x, p.pos.z) > p.pos.y + 2.5;
		(tunnel ? allTunnel : allOpen)++;
		if(tunnel != dry) allWrongRain++;
	}
	check(valid, "all positions are valid");
	check(clear, "no sign is on the road");
	check(inWalls == 0, "no sign is in a wall");
	game.stopGame(false);
}

static void testHelp(const char *car, const char *track)
{
	int timesOff[3];
	bool finished[3];
	float progress[3];
	for(int mode = 0; mode < 3; mode++)
	{
		CHeadlessGame game;
		CCarelessPlayer player((CDrivingAid::eMode(mode)));
		if(!load(game, player, car, track)) return;
		game.setStartTime();
		const CCar *c = (const CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
		while(theWorld->m_LastTime < 240.0 && game.step(0.02))
			if(c->m_RuleStatus.state > CCarRuleStatus::eRacing) break;
		finished[mode] = c->m_RuleStatus.state == CCarRuleStatus::eFinished;
		timesOff[mode] = player.m_TimesOff;
		progress[mode] = float(player.m_LinePos) / player.m_Line.size();
		static const char *names[] = {"no help", "brakes", "full"};
		fprintf(stderr, "%-26s %-8s %s t=%5.1f, %3.0f%% of the track, %d times off the road\n", track, names[mode],
			finished[mode] ? "finished" : "stopped ", theWorld->m_LastTime, 100.0 * progress[mode], timesOff[mode]);
		if(!finished[mode] && getenv("ROADTEST_VERBOSE") != nullptr)
		{
			const SLinePoint &p = player.m_Line[player.m_LinePos];
			const CTrack *t = theWorld->getTrack();
			int x = int(p.pos.x / TILESIZE + 0.5), z = int(p.pos.z / TILESIZE + 0.5);
			CString tiles;
			for(int h = 0; h < t->m_H; h++)
			{
				int model = t->m_Track[h + t->m_H * (z + t->m_W * x)].m_Model;
				if(model != 0) tiles += theWorld->getTileModel(model)->getFilename() + " ";
			}
			fprintf(stderr, "     stuck on %s piece %d, car %.1f %.1f %.1f, line %.1f %.1f %.1f, %.2f m/s, gear %d\n", tiles.c_str(), p.piece,
				c->m_Position.x, c->m_Position.y, c->m_Position.z, p.pos.x, p.pos.y, p.pos.z, c->m_Velocity.abs(), c->m_Engine.m_Gear);
		}
		game.stopGame(false);
	}
	//Not always zero: a player who keeps steering to the wrong side is allowed to leave the road
	check(finished[2] && timesOff[2] <= 3 && 4 * timesOff[2] < timesOff[0], "a careless driver mostly stays on the road with full help");
	check(timesOff[0] > timesOff[1] || progress[0] < progress[1], "the brakes help");
}

static void testSteering(const char *car, const char *track, bool analog)
{
	CHeadlessGame game;
	CCarelessPlayer player(CDrivingAid::eFull);
	player.m_Stubborn = true;
	player.m_Analog = analog;
	if(!load(game, player, car, track)) return;
	game.setStartTime();
	//On a real computer, not every frame takes the same time
	static const float steps[] = {0.007, 0.007, 0.014, 0.007, 0.010, 0.021, 0.007};
	const CCar *c = (const CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	for(int i = 0; theWorld->m_LastTime < 60.0 && game.step(steps[i % 7]); i++)
		if(c->m_RuleStatus.state > CCarRuleStatus::eRacing) break;
	float time = std::max(1.0f, theWorld->m_LastTime);
	fprintf(stderr, "%-26s %-8s t=%5.1f, %.0f%% of the steering is left, %.0f%% against the help, trembles %.2f times/s, largest jump %.2f\n", track, analog ? "gamepad" : "keyboard",
		time, 100.0 * player.m_MinAuthority, 100.0 * player.m_MinAgainst, player.m_Trembles / time, player.m_MaxJump);
	check(player.m_MinAuthority > 0.15 && player.m_MinAgainst > 0.7, "the player can always steer");
	check(player.m_Trembles / time < 2.5, "the steering wheel doesn't tremble");
	check(player.m_MaxJump < 0.35, "the steering wheel doesn't jump");
	game.stopGame(false);
}

//The player leaves the main route of the default track, and the help and the signs have to accept that
static void testSideRoute()
{
	CHeadlessGame game;
	CCarelessPlayer player(CDrivingAid::eFull);
	player.m_Route = 1;
	player.m_Brakes = true;
	if(!load(game, player, "cars/ferrarispider.conf", "tracks/default.track")) return;

	CDrivingLine line, mainLine;
	line.create(1);
	mainLine.create();
	int signs = 0;
	for(const SRoadSign &s : createRoadSigns())
	{
		float distance = 1e9, mainDistance = 1e9;
		for(const SLinePoint &p : line) distance = std::min(distance, float((p.pos - s.position).abs()));
		for(const SLinePoint &p : mainLine) mainDistance = std::min(mainDistance, float((p.pos - s.position).abs()));
		if(distance < 15.0 && mainDistance > 30.0) signs++;
	}

	//Start just before the junction
	game.setStartTime();
	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
	while(theWorld->m_LastTime < 0.5) game.step(0.02);
	CMatrix orientation;
	orientation.targetZ(line[1].pos - line[12].pos, true);
	car->placeAt(line[12].pos + CVector(0, 0.8, 0), orientation);
	player.m_TimesOff = 0;
	player.m_LinePos = 12;
	int frames = 0;

	//The co-driver has to know both ways before the junction, and then only the right one
	CCoDriver driver;
	bool other = false, corner = false, wrong = false;
	while(theWorld->m_LastTime < 14.0 && game.step(0.02))
	{
		if(player.m_LinePos < 75) player.m_OnRoute = 0; //before the junction, nobody can know it
		else frames++;
		driver.update(*car);
		const std::vector<CCoDriver::SCall> &calls = driver.getCalls();
		for(const CCoDriver::SCall &c : calls)
		{
			if(c.otherWay && player.m_LinePos < 60) other = true;
			if(c.otherWay && player.m_LinePos > 100) wrong = true;
		}
		for(const CCoDriver::SCall &c : calls)
			if(c.type == SRoadSign::eSharpRight && c.speed <= 70 && c.distance > 20.0) corner = true;
	}
	check(corner, "the co-driver announces the corner into the side route");
	check(other, "the co-driver knows the other way at the junction");
	check(!wrong, "the co-driver forgets the other way after the junction");
	fprintf(stderr, "side route: %d signs, the help follows for %d%% of the time, %d times off the road, point %d\n",
		signs, 100 * player.m_OnRoute / std::max(1, frames), player.m_TimesOff, player.m_LinePos);
	check(signs > 10, "a side route has signs");
	check(player.m_OnRoute > 0.9 * frames && frames > 50, "the help follows the player into a side route");
	check(player.m_LinePos > 90 && player.m_TimesOff == 0, "the player gets into the side route");
	game.stopGame(false);
}

static void testUrgency()
{
	CHeadlessGame game;
	CCarelessPlayer player(CDrivingAid::eOff);
	if(!load(game, player, "cars/ferrarispider.conf", "tracks/corners.track")) return;
	game.setStartTime();
	CDrivingLine line;
	line.create();
	std::vector<SPaceNote> notes = createPaceNotes(line);
	CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);

	//The first corner that has enough road before it
	for(const SPaceNote &n : notes)
	{
		if(!n.isCorner || n.isWide() || n.recommended || n.begin < 60) continue;
		unsigned int from = n.begin - 25;
		bool free = true;
		for(const SPaceNote &other : notes)
			if(other.begin < n.begin && other.end >= from) free = false;
		if(!free) continue;

		CMatrix orientation;
		orientation.targetZ(line[from - 1].pos - line[from].pos, true);
		CCoDriver driver;
		static const float speeds[] = {5.0, 27.0, 60.0};
		for(int i = 0; i < 3; i++)
		{
			car->placeAt(line[from].pos + CVector(0, 0.8, 0), orientation);
			car->m_Velocity = speeds[i] * line.getDirection(from);
			driver.update(*car);
			check(!driver.getCalls().empty(), "the co-driver sees the corner");
			if(driver.getCalls().empty()) break;
			const CCoDriver::SCall &c = driver.getCalls()[0];
			fprintf(stderr, "co-driver: %.0f km/h, limit %d in %.0f m: urgency %d\n", 3.6 * speeds[i], c.speed, c.distance, c.urgency);
			check(c.type == n.type && c.speed == n.speed, "it is the right corner");
			check(i == 1 || c.urgency == (i == 0 ? CCoDriver::eCalm : CCoDriver::eUrgent), "the co-driver warns only when it's necessary");
		}
		game.stopGame(false);
		return;
	}
	check(false, "there is a corner to test");
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	if(argc > 3 && strcmp(argv[2], "signs") == 0)
	{
		for(int i = 3; i < argc; i++) testSigns(argv[i]);
		fprintf(stderr, "%d of %d corners at a crest have a warning\n", allWarned, allCrests);
		fprintf(stderr, "rain: %d places in tunnels, %d on open roads, %d wrong\n", allTunnel, allOpen, allWrongRain);
		check(allTunnel > 20 && allOpen > 100 && allWrongRain == 0, "it only rains outside");
		check(4 * allWarned >= 3 * allCrests, "most corners at a crest have a warning");
	}
	else if(argc > 4 && strcmp(argv[2], "help") == 0)
		for(int i = 4; i < argc; i++) testHelp(argv[3], argv[i]);
	else if(argc > 4 && strcmp(argv[2], "steer") == 0)
	{
		for(int i = 4; i < argc; i++)
		{
			testSteering(argv[3], argv[i], false);
			testSteering(argv[3], argv[i], true);
		}
		testSideRoute();
		testUrgency();
	}
	else
		return 2;
	return failures == 0 ? 0 : 1;
}
