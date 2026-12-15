#include "EngineInputBridge.h"

#include <SDL.h>
#include <math.h>

int SourceEngineIOSPostTouchEvent(int action, int finger_id, float x, float y, float dx, float dy)
{
	if (SDL_WasInit(SDL_INIT_EVENTS) == 0 ||
	    finger_id < 0 || finger_id >= SOURCE_ENGINE_IOS_MAX_TOUCHES ||
	    !isfinite(x) || !isfinite(y) || !isfinite(dx) || !isfinite(dy)) {
		return 0;
	}

	SDL_Event event = {0};
	switch (action) {
	case SOURCE_ENGINE_IOS_TOUCH_DOWN:
		event.type = SDL_FINGERDOWN;
		break;
	case SOURCE_ENGINE_IOS_TOUCH_MOTION:
		event.type = SDL_FINGERMOTION;
		break;
	case SOURCE_ENGINE_IOS_TOUCH_UP:
		event.type = SDL_FINGERUP;
		break;
	default:
		return 0;
	}

	event.tfinger.timestamp = SDL_GetTicks();
	event.tfinger.touchId = 0;
	event.tfinger.fingerId = finger_id;
	event.tfinger.x = x;
	event.tfinger.y = y;
	event.tfinger.dx = dx;
	event.tfinger.dy = dy;
	event.tfinger.pressure = action == SOURCE_ENGINE_IOS_TOUCH_UP ? 0.0f : 1.0f;

	return SDL_PushEvent(&event) == 1;
}

int SourceEngineIOSHasSDLEventQueue(void)
{
	return SDL_WasInit(SDL_INIT_EVENTS) != 0;
}
