/*
Checks the gamepad code with virtual devices.
*/
#include <cmath>
#include <cstdio>

#include "gamepad.h"

static int failures = 0;

static void check(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static unsigned int handleEvents(CGamepads &pads)
{
	unsigned int ret = 0;
	SDL_Event event;
	SDL_JoystickUpdate(); //virtual devices use the values from the last update
	while(SDL_PollEvent(&event))
	{
		unsigned int code = pads.handleEvent(event);
		if(code != 0) ret = code;
	}
	return ret;
}

int main()
{
	//Names
	bool same = true;
	int names = 0;
	for(unsigned int code = JOYSTICK; code < JOYSTICK + 2 * JOY_NUMCODES; code++)
	{
		CString name = CGamepads::code2name(code);
		if(name == "" || (name.inStr("axis0") >= 0) || (name.inStr("axis1+") >= 0) || (name.inStr("axis1-") >= 0))
			continue; //axis 0 and 1 are called left, right, up and down
		names++;
		if(CGamepads::name2code(name) != code) same = false;
	}
	check(same && names > 300, "all codes have a name that can be read back");
	check(CGamepads::name2code("joy0button0") == JOYSTICK + JOY_BTN, "names of old configuration files still work");
	check(CGamepads::name2code("j") == 0 && CGamepads::name2code("joy") == 0 &&
			CGamepads::name2code("joy9up") == 0 && CGamepads::name2code("joy0button999") == 0 &&
			CGamepads::name2code("joy0axis3") == 0,
		"invalid names are refused");

	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
	SDL_SetMainReady();
	if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0)
	{
		fprintf(stderr, "FAIL SDL doesn't start: %s\n", SDL_GetError());
		return 1;
	}

	{
		CGamepads pads;
		pads.openAll();
		handleEvents(pads);
		//There can be real devices on this computer
		unsigned int n = 0;
		while(pads.isConnected(n)) n++;

		int device = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
			SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
		if(device < 0)
		{
			fprintf(stderr, "skipped: no virtual devices: %s\n", SDL_GetError());
			SDL_Quit();
			return failures == 0 ? 0 : 1;
		}
		handleEvents(pads);
		check(pads.isConnected(n), "a new gamepad is opened");
		SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(device);
		SDL_Joystick *js = SDL_JoystickFromInstanceID(id);
		unsigned int base = JOYSTICK + n * JOY_NUMCODES;

		SDL_JoystickSetVirtualAxis(js, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
		SDL_JoystickSetVirtualAxis(js, SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
		handleEvents(pads);
		unsigned int gas = CGamepads::onJoystick(CGamepads::name2code("joy0axis5+"), n);
		check(pads.getValue(gas) == 0.0f, "a released trigger is 0");
		SDL_JoystickSetVirtualAxis(js, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, 32767);
		check(handleEvents(pads) == gas, "a trigger can be used as a button");
		check(pads.getValue(gas) > 0.99f, "a pressed trigger is 1");

		SDL_JoystickSetVirtualAxis(js, SDL_CONTROLLER_AXIS_LEFTX, 3000);
		handleEvents(pads);
		check(pads.getValue(base + JOY_RIGHT) == 0.0f, "the dead zone works");
		SDL_JoystickSetVirtualAxis(js, SDL_CONTROLLER_AXIS_LEFTX, -18000);
		handleEvents(pads);
		float half = pads.getValue(base + JOY_LEFT);
		check(half > 0.3 && half < 0.6 && pads.getValue(base + JOY_RIGHT) == 0.0f, "steering is gradual");

		SDL_JoystickSetVirtualButton(js, SDL_CONTROLLER_BUTTON_B, 1);
		unsigned int code = handleEvents(pads);
		check(code == base + JOY_BTN + SDL_CONTROLLER_BUTTON_B, "a button gives its code");
		check(pads.getMenuKey(code) == SDLK_ESCAPE, "B goes back in menus");
		check(pads.wasPressed(code) && !pads.wasPressed(code), "a press is reported once");
		check(pads.isPressed(code), "the button is still down");
		check(handleEvents(pads) == 0, "a button that is held gives no new code");

		SDL_JoystickDetachVirtual(SDL_NumJoysticks() - 1);
		handleEvents(pads);
		check(!pads.isConnected(n) && pads.getValue(code) == 0.0f, "disconnecting works");

		SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
			SDL_CONTROLLER_AXIS_MAX, SDL_CONTROLLER_BUTTON_MAX, 0);
		handleEvents(pads);
		check(pads.isConnected(n), "a reconnected gamepad gets the same number");
	}

	SDL_Quit();
	return failures == 0 ? 0 : 1;
}
