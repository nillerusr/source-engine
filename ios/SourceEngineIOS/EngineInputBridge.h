#ifndef SOURCE_ENGINE_IOS_ENGINE_INPUT_BRIDGE_H
#define SOURCE_ENGINE_IOS_ENGINE_INPUT_BRIDGE_H

#include "../../public/inputsystem/ios_touch_bridge.h"

int SourceEngineIOSPostTouchEvent(int action, int finger_id, float x, float y, float dx, float dy);
int SourceEngineIOSHasSDLEventQueue(void);

#endif
