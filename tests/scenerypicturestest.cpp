//The track editor offers all pictures that fit, also those of the player.
#include <algorithm>
#include <cstdio>

#include "datafile.h"
#include "scenerypictures.h"
#include "usmisc.h"

static int numErrors = 0;

static void check(bool ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) numErrors++;
}

static bool has(const std::vector<CString> &files, const char *file)
{
	return std::count(files.begin(), files.end(), CString(file)) == 1;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);

	for(const char *file : {"environment/Mine.PNG", "environment/night-clouds.png", "environment/notes.txt"})
	{
		CDataFile f(file, true);
		f.writel("test");
	}

	const CString current = "environment/clouds.rgba", other = "textures/other.png";
	const std::vector<CString> clouds = getSceneryPictures(eCloudPicture, current), horizons = getSceneryPictures(eHorizonPicture, other);
	check(has(clouds, "environment/clouds.rgba") && !has(clouds, "environment/alpine-horizon.png"), "clouds");
	check(has(horizons, "environment/alpine-horizon.png") && has(horizons, "environment/winter-horizon.png") && !has(horizons, "environment/clouds.rgba"), "backgrounds");
	check(has(clouds, "environment/Mine.PNG") && has(horizons, "environment/Mine.PNG"), "a picture of the player");
	check(has(clouds, "environment/night-clouds.png") && !has(horizons, "environment/night-clouds.png"), "clouds of the player");
	check(!has(clouds, "environment/notes.txt") && !has(clouds, "environment/rain.wav") && !has(horizons, "environment/spheremap.rgb"), "no other files");
	check(has(horizons, "textures/other.png") && !has(clouds, "textures/other.png"), "the current one is always there");

	for(const CString &file : clouds)
		if(file.inStr("heaped") >= 0 || file.inStr("veil") >= 0) check(getPictureName(file).inStr(".") < 0 && getPictureName(file).inStr("-") < 0, file.c_str());
	check(has(clouds, "environment/heaped-clouds.png") && has(clouds, "environment/veil-clouds.png"), "other clouds");
	for(const CString &file : getSceneryPictures(eHorizonPicture, ""))
		if(file.inStr("horizon") >= 0) check(getPictureName(file).inStr("horizon") < 0, file.c_str());
	check(getPictureName("environment/Mine.PNG") == "Mine" && getPictureName(other) == "textures/other", "names of other pictures");
	return numErrors == 0 ? 0 : 1;
}
