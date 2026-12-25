//Packages with tiles and tracks: import, export, and all kinds of wrong packages
#include <cstdio>
#include <functional>

#include "aiplayercar.h"
#include "cfile.h"
#include "datafile.h"
#include "headlessgame.h"
#include "package.h"
#include "usmisc.h"

static int failures = 0;

static void check(bool ok, const CString &what)
{
	printf("%s: %s\n", ok ? "ok" : "FAILED", what.c_str());
	if(!ok) failures++;
}

static CBinBuffer toBuffer(const CString &text)
{
	CBinBuffer ret;
	for(char c : text) ret.push_back(c);
	return ret;
}

static CString toText(const CBinBuffer &data)
{
	CString ret;
	for(unsigned char c : data) ret += (char)c;
	return ret;
}

typedef std::vector<SZipEntry> CFiles;

static SPackage read(const CFiles &files)
{
	CFile f("test.zip", true);
	f.writeBytes(writeZip(files));
	f.close();
	return readPackage("test.zip");
}

static SZipEntry &find(CFiles &files, const CString &name)
{
	for(SZipEntry &e : files)
		if(e.name.right(name.length()) == name) return e;
	printf("FAILED: no file %s\n", name.c_str());
	exit(1);
}

static void replace(SZipEntry &file, const CString &from, const CString &to)
{
	CString text = toText(file.data);
	const int pos = text.inStr(from);
	if(pos < 0)
	{
		printf("FAILED: \"%s\" isn't in %s\n", from.c_str(), file.name.c_str());
		exit(1);
	}
	file.data = toBuffer(text.mid(0, pos) + to + text.mid(pos + from.length()));
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	theMainConfig->setValue("simulation", "difficulty", "off");
	const CString example = argv[argc - 1];

	CFiles good;
	for(const char *name : {"pack.conf", "hump.conf", "hump.glb", "stripes.png"})
		good.push_back({CString("Some folder/tiles/example/") + name, CFile(example + "/" + name).readBytes(1 << 20)});

	int questions = 0;
	bool answer = true;
	auto ask = [&](const CString &)
	{
		questions++;
		return answer;
	};
	std::vector<CString> removed;
	auto removeTrack = [&](const CString &track)
	{ removed.push_back(track); };

	//A track that uses the tile
	CString track = toText(CDataFile("tracks/small.track").readBytes(1 << 20));
	{
		SZipEntry t = {"tracks/My hump.track", toBuffer(track)};
		replace(t, "tiles/roadhoriz.conf", "tiles/example/hump.conf");
		track = toText(t.data);
	}
	for(const CString &file : getDataDirContents("tiles/example")) deleteDataFile("tiles/example/" + file);
	deleteDataFile("tracks/My hump.track");
	check(read({{"My hump.track", toBuffer(track)}}).error != "", "a track without its tiles is refused");

	SPackage package = read(good);
	check(package.error == "" && package.packs.size() == 1 && package.packs[0].id == "example", "the example is valid" + (": " + package.error));
	installPackage(package, ask, removeTrack);
	check(dataFileExists("tiles/example/hump.glb") && questions == 0, "it is installed");
	installPackage(package, ask, removeTrack);
	check(questions == 0, "the same again is no problem");

	CFiles changed = good;
	replace(find(changed, "hump.conf"), "Hump", "Other hump");
	answer = false;
	installPackage(read(changed), ask, removeTrack);
	check(questions == 1 && CDataFile("tiles/example/hump.conf").readBytes(1 << 20) == find(good, "hump.conf").data, "nothing is replaced without a yes");
	answer = true;

	package = read({{"My hump.track", toBuffer(track)}});
	check(installPackage(package, ask, removeTrack) == std::vector<CString>{"tracks/My hump.track"}, "now the track can be installed");

	//There and back again
	const CString exported = exportTrack("tracks/My hump.track");
	check(exported != "", "export");
	package = readPackage(exported);
	check(package.error == "" && package.tracks.size() == 1 && package.packs.size() == 1 && package.packs[0].files.size() == 4, "the track is exported with its tiles");
	for(const CString &file : getDataDirContents("tiles/example")) deleteDataFile("tiles/example/" + file);
	installPackage(package, ask, removeTrack);
	check(removed.size() == 1 && dataFileExists("tiles/example/stripes.png"), "and imported again");

	//Can it be driven?
	{
		CHeadlessGame game;
		CAIPlayerCar player;
		CObjectChoice choice;
		choice.m_Filename = "cars/ferrarispider.conf";
		choice.m_PlayerName = "test";
		game.initLocalGame("tracks/My hump.track");
		bool ok = game.addPlayer(&player, choice) && game.readyAndLoad(), finished = false;
		float high = 0.0;
		if(ok)
		{
			game.setStartTime();
			CCar *car = (CCar *)theWorld->getMovingObject(player.m_MovingObjectId);
			for(int i = 0; i < 10000 && !finished; i++)
			{
				game.step(0.02);
				high = std::max(high, float(car->m_Position.y));
				finished = car->m_RuleStatus.state == CCarRuleStatus::eFinished;
			}
		}
		printf("highest place: %.1f m\n", high);
		check(ok && finished && high > 2.0, "a car drives over the hump");
	}

	//Wrong packages
	auto wrong = [&](const char *what, const std::function<void(CFiles &)> &change)
	{
		CFiles files = good;
		change(files);
		const SPackage p = read(files);
		printf("   %s\n", p.error.c_str());
		check(p.error != "" && p.isEmpty(), what);
	};
	wrong("a newer format", [](CFiles &f) { replace(find(f, "pack.conf"), "format = 1", "format = 2"); });
	wrong("no format", [](CFiles &f) { replace(find(f, "pack.conf"), "format = 1", ""); });
	wrong("a name that leaves the folder", [](CFiles &f) { replace(find(f, "pack.conf"), "id = example", "id = ../cars"); });
	wrong("a missing model", [](CFiles &f) { find(f, "hump.glb").name = "tiles/example/other.glb"; });
	wrong("a missing picture", [](CFiles &f) { replace(find(f, "hump.conf"), "stripes.png", "strips.png"); });
	wrong("a file of the computer", [](CFiles &f) { replace(find(f, "hump.conf"), "tiles/example/stripes.png", "textures/../../secret.png"); });
	wrong("too few pictures", [](CFiles &f) { replace(find(f, "hump.conf"), ";tiles/example/stripes.png", ""); });
	wrong("a road without an exit", [](CFiles &f) { replace(find(f, "hump.conf"), "out_number = 1", "out_number = 0"); });
	wrong("a road that goes nowhere", [](CFiles &f) { replace(find(f, "hump.conf"), "out_0 = 0,0,1", "out_0 = 0,0,0"); });
	wrong("a program", [](CFiles &f) { f.push_back({"Some folder/tiles/example/virus.exe", toBuffer("MZ")}); });
	wrong("a name of a Windows device", [](CFiles &f) { f.push_back({"Some folder/tiles/example/con.txt", toBuffer("x")}); });
	wrong("the same name twice", [](CFiles &f) { f.push_back({"Some folder/tiles/example/HUMP.conf", find(f, "hump.conf").data}); });
	wrong("a damaged model", [](CFiles &f) { find(f, "hump.glb").data.resize(500); });
	wrong("a damaged picture", [](CFiles &f) { find(f, "stripes.png").data.resize(40); });
	wrong("no picture at all", [](CFiles &f) { find(f, "stripes.png").data = toBuffer("\x01 this is text"); });
	wrong("no tiles", [](CFiles &f) { f.resize(1); });

	//Everything outside of the folder of the pack is ignored
	CFiles outside = good;
	outside.push_back({"../../evil.conf", toBuffer("x")});
	outside.push_back({"cars/evil.conf", toBuffer("x")});
	package = read(outside);
	check(package.error == "" && package.packs[0].files.size() == 4, "other files are ignored");
	check(read({{"race.trk", toBuffer("x")}}).isEmpty() && read({{"race.trk", toBuffer("x")}}).error == "", "tracks of the original Stunts are not for this");

	//Cars
	CFiles car;
	{
		CString conf = toText(CDataFile("cars/ferrarispider.conf").readBytes(1 << 20));
		for(int pos; (pos = conf.inStr("cars/ferrarispider/")) >= 0;) conf = conf.mid(0, pos) + "cars/mycar/" + conf.mid(pos + 19);
		car.push_back({"Pack/cars/mycar.conf", toBuffer(conf)});
		for(const CString &file : getDataDirContents("cars/ferrarispider"))
			if(file[0] != '.') car.push_back({"Pack/cars/mycar/" + file, CDataFile("cars/ferrarispider/" + file).readBytes(1 << 24)});
		car.push_back({"Pack/cars/mycar/readme.txt", toBuffer("x")});
		for(const CString &file : getDataDirContents("cars/mycar")) deleteDataFile("cars/mycar/" + file);
		deleteDataFile("cars/mycar.conf");
	}
	package = read(car);
	check(package.error == "" && package.cars.size() == 1 && package.cars[0].name == "Ferrari Spider", "a car" + (": " + package.error));
	std::vector<CString> cars;
	questions = 0;
	installPackage(package, ask, removeTrack, &cars);
	check(cars == std::vector<CString>{"cars/mycar.conf"} && questions == 0 && dataFileExists("cars/mycar/body.glb") && !dataFileExists("cars/mycar/readme.txt"), "it is installed");
	cars.clear();
	installPackage(package, ask, removeTrack, &cars);
	check(cars.size() == 1 && questions == 0, "the same car again is no problem");
	{
		CFiles other = car;
		replace(other[0], "Ferrari Spider", "Another car");
		cars.clear();
		answer = false;
		installPackage(read(other), ask, removeTrack, &cars);
		answer = true;
		check(cars.empty() && questions == 1, "a car is not replaced without a yes");

		other = car;
		for(const SZipEntry &e : good) other.push_back(e);
		other.push_back({"My hump.track", toBuffer(track)});
		for(SZipEntry e : car)
		{
			CString name = e.name;
			const int pos = name.inStr("mycar");
			e.name = name.mid(0, pos) + "second" + name.mid(pos + 5);
			CString text = toText(e.data);
			if(e.name.right(5) == ".conf")
				for(int p; (p = text.inStr("cars/mycar/")) >= 0;) text = text.mid(0, p) + "cars/second/" + text.mid(p + 11);
			e.data = toBuffer(text);
			other.push_back(e);
		}
		package = read(other);
		check(package.cars.size() == 2 && package.packs.size() == 1 && package.tracks.size() == 1, "cars, tiles and a track in one package");
	}
	{
		//The checks fit to the cars of the game
		int number = 0;
		CString problems;
		for(const CString &file : getDataDirContents("cars", ".conf"))
		{
			const CString id = file.mid(0, file.length() - 5);
			CFiles files = {{file, CDataFile("cars/" + file).readBytes(1 << 20)}};
			for(const CString &f : getDataDirContents("cars/" + id))
				if(f[0] != '.') files.push_back({id + "/" + f, CDataFile("cars/" + id + "/" + f).readBytes(1 << 24)});
			if(files.size() < 2) continue; //its folder has another name
			number++;
			problems += read(files).error;
		}
		check(number > 15 && problems == "", CString().format("%d cars of the game as packages", 100, number) + problems);
	}
	auto wrongCar = [&](const char *what, const std::function<void(CFiles &)> &change)
	{
		CFiles files = car;
		change(files);
		const SPackage p = read(files);
		printf("   %s\n", p.error.c_str());
		check(p.error != "" && p.isEmpty(), what);
	};
	wrongCar("a car without its model", [](CFiles &f) { find(f, "body.glb").name = "other.glb"; });
	wrongCar("a car with a damaged model", [](CFiles &f) { find(f, "wheel.glb").data.resize(300); });
	wrongCar("a car with a damaged picture", [](CFiles &f) { find(f, "steer.png").data.resize(40); });
	wrongCar("a car with a file of the computer", [](CFiles &f) { replace(f[0], "cars/mycar/body.glb", "cars/mycar/../../secret.glb"); });
	wrongCar("a car with another file of the computer", [](CFiles &f) { replace(f[0], "cars/generic/license.jpg", "/etc/hostname"); });
	wrongCar("a car that changes files of all cars", [](CFiles &f) {
		replace(f[0], "cars/generic/engine2.wav", "cars/generic/other.wav");
		f.push_back({"Pack/cars/generic/other.wav", toBuffer("RIFF")});
	});
	wrongCar("a car with a wrong sound", [](CFiles &f) {
		replace(f[0], "cars/generic/engine2.wav", "cars/mycar/engine.wav");
		f.push_back({"Pack/cars/mycar/engine.wav", toBuffer("This is not a sound, but it is long enough for one")});
	});
	wrongCar("a wrong name of a car", [](CFiles &f) { f[0].name = "Pack/cars/My car.conf"; });

	//Damaged archives must not do any harm
	CFile f("test.zip", true);
	f.writeBytes(writeZip(good));
	f.close();
	const CBinBuffer archive = CFile("test.zip").readBytes(1 << 24);
	srand(1);
	for(int i = 0; i < 400; i++)
	{
		CBinBuffer damaged = archive;
		for(int j = 0; j < 1 + i % 5; j++) damaged[rand() % damaged.size()] = rand();
		if(i % 7 == 0) damaged.resize(rand() % damaged.size());
		CFile out("test.zip", true);
		out.writeBytes(damaged);
		out.close();
		readPackage("test.zip");
	}
	check(true, "damaged archives");
	return failures == 0 ? 0 : 1;
}
