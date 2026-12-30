//The camera of the track editor: moving the view, and the view from above.
#include <cmath>
#include <cstdio>
#include <initializer_list>

#include "tecamera.h"
#include "usmacros.h"

static int numErrors = 0;

static void check(bool ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "FAIL", what);
	if(!ok) numErrors++;
}

static bool isClose(const CVector &a, const CVector &b, float limit)
{
	return (a - b).abs() < limit;
}

int main()
{
	const float aspect = 1.6;
	CTECamera camera;
	const CVector target(300, 0, 480);
	camera.setTargetPos(target);
	CVector point, moved;
	check(camera.getPointAt(0, 0, aspect, 0.0, point) && isClose(point, target, 0.5), "3D: the target is in the middle");
	check(!camera.getPointAt(0, 1000, aspect, 0.0, point), "3D: there is no land in the sky");
	check(camera.isVisible(target, aspect, 0.9) && !camera.isVisible(target + CVector(0, 0, 2000), aspect, 0.9), "3D: what can be seen");

	//The place under the mouse stays there: from the middle to a place that is a bit away
	for(float turn : {0.0, 1.0, 2.5})
	{
		camera.setTargetPos(target);
		camera.turnRight(turn);
		camera.pan(0.02, 0.01);
		check(camera.getPointAt(2.0 * 0.02 / aspect, 2.0 * 0.01, aspect, 0.0, moved) && isClose(moved, target, 3.0), "3D: the land follows the mouse");
	}
	const CVector offset = camera.getPosition() - camera.getTargetPos();

	camera.setTopView(true);
	const float length = 30 * TILESIZE, width = 20 * TILESIZE;
	camera.showArea(CVector(0.5 * length, 0, 0.5 * width), length, width, aspect);
	bool corners = true;
	for(float x : {0.0f, length})
		for(float z : {0.0f, width}) corners = corners && camera.isVisible(CVector(x, 0, z), aspect, 1.01);
	check(corners, "2D: the whole track can be seen");
	CVector north, east;
	check(camera.getPointAt(0, 0.5, aspect, 0.0, north) && north.z < 0.5 * width - 10.0 && fabs(north.x - 0.5 * length) < 0.5, "2D: north is up");
	check(camera.getPointAt(0.5, 0, aspect, 0.0, east) && east.x > 0.5 * length + 10.0 && fabs(east.z - 0.5 * width) < 0.5, "2D: east is right");
	check(camera.getPointAt(0.5, 0.5, aspect, 0.0, point) && camera.getPointAt(0.5, 0.5, aspect, 100.0, moved) &&
		fabs(point.x - moved.x) + fabs(point.z - moved.z) < 0.1, "2D: hills don't move anything to the side");

	for(int quarter = 0; quarter < 4; quarter++)
	{
		camera.getPointAt(-0.4, 0.2, aspect, 0.0, point);
		camera.pan(0.3 * 0.5 * aspect, -0.5 * 0.5);
		check(camera.getPointAt(-0.1, -0.3, aspect, 0.0, moved) && isClose(point, moved, 0.5), "2D: the land follows the mouse exactly");
		camera.turnRight(0.15);
	}
	camera.getPointAt(0, 0.5, aspect, 0.0, north);
	camera.getPointAt(0, 0, aspect, 0.0, point);
	check(north.z < point.z - 10.0 && fabs(north.x - point.x) < 0.5, "2D: four quarters are a whole turn");

	camera.setTargetPos(target);
	camera.setTopView(false);
	check(isClose(camera.getPosition() - target, offset, 0.5), "3D: the old direction and distance are back");

	return numErrors == 0 ? 0 : 1;
}
