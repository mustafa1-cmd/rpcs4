#include "ScePad.hpp"
#include <Logger.hpp>
#include <Loaders/Module.hpp>
#include <OS/Libraries/SceUserService/SceUserService.hpp>


namespace PS4::OS::Libs::ScePad {

MAKE_LOG_FUNCTION(log, lib_scePad);

void init(Module& module) {
    module.addSymbolExport("hv1luiJrqQM", "scePadInit", "libScePad", "libScePad", (void*)&scePadInit);
    module.addSymbolExport("xk0AcarP3V4", "scePadOpen", "libScePad", "libScePad", (void*)&scePadOpen);
    module.addSymbolExport("YndgXqQVV7c", "scePadReadState", "libScePad", "libScePad", (void*)&scePadReadState);
    module.addSymbolExport("q1cHNfGycLI", "scePadRead", "libScePad", "libScePad", (void*)&scePadRead);
    module.addSymbolExport("gjP9-KQzoUk", "scePadGetControllerInformation", "libScePad", "libScePad", (void*)&scePadGetControllerInformation);
    module.addSymbolExport("RR4novUEENY", "scePadSetLightBar", "libScePad", "libScePad", (void*)&scePadSetLightBar);
    module.addSymbolExport("yFVnOdGxvZY", "scePadSetVibration", "libScePad", "libScePad", (void*)&scePadSetVibration);
    
    module.addSymbolStub("6ncge5+l5Qs", "scePadClose", "libScePad", "libScePad");
    module.addSymbolStub("DscD1i9HX1w", "scePadResetLightBar", "libScePad", "libScePad");
    module.addSymbolStub("rIZnR6eSpvk", "scePadResetOrientation", "libScePad", "libScePad");
    module.addSymbolStub("clVvL4ZDntw", "scePadSetMotionSensorState", "libScePad", "libScePad");
    module.addSymbolStub("vDLMoJLde8I", "scePadSetTiltCorrectionState", "libScePad", "libScePad");
    module.addSymbolStub("r44mAxdSG+U", "scePadSetAngularVelocityDeadbandState", "libScePad", "libScePad");
    module.addSymbolStub("DmBx8K+jDWw", "scePadSetProcessPrivilege", "libScePad", "libScePad");
    module.addSymbolStub("kiA9bZhbnAg", "scePadGetIdleCount", "libScePad", "libScePad");
    module.addSymbolStub("qtasqbvwgV4", "scePadGetCapability", "libScePad", "libScePad");
}

ScePadData pad_state;

SDL_GameController* findController() {
    SDL_GameController* fallback = nullptr;
    const int joystickCount = SDL_NumJoysticks();

    // Prefer the native PS5 mapping when a DualSense is connected.
    for (int i = 0; i < joystickCount; ++i) {
        if (!SDL_IsGameController(i))
            continue;

        SDL_GameController* candidate = SDL_GameControllerOpen(i);
        if (!candidate) {
            log("Could not open controller %d: %s\n", i, SDL_GetError());
            continue;
        }

        if (SDL_GameControllerGetType(candidate) == SDL_CONTROLLER_TYPE_PS5) {
            log("DualSense controller detected: %s\n",
                SDL_GameControllerName(candidate));
            if (fallback)
                SDL_GameControllerClose(fallback);
            return candidate;
        }

        if (!fallback)
            fallback = candidate;
        else
            SDL_GameControllerClose(candidate);
    }

    if (fallback)
        log("Using compatible controller: %s\n",
            SDL_GameControllerName(fallback));
    return fallback;
}

void refreshController() {
    if (controller && !SDL_GameControllerGetAttached(controller)) {
        log("Controller disconnected\n");
        SDL_GameControllerClose(controller);
        controller = nullptr;
    }

    if (!controller)
        controller = findController();
}

void clearState() {
    pad_state.buttons = 0;
    pad_state.left_stick.x = 0x80;
    pad_state.left_stick.y = 0x80;
    pad_state.right_stick.x = 0x80;
    pad_state.right_stick.y = 0x80;
    pad_state.analog_buttons.l2 = 0;
    pad_state.analog_buttons.r2 = 0;
}

void pressButton(ScePadButtonDataOffset button) {
    pad_state.buttons |= button;
}

void setStickX(ScePadAnalogStick& stick, float val) {
    stick.x = std::clamp<float>(((val + 1.0f) / 2.0f) * 255, 0, 255);
}

void setStickY(ScePadAnalogStick& stick, float val) {
    stick.y = std::clamp<float>(((val + 1.0f) / 2.0f) * 255, 0, 255);
}

static constexpr float deadzone = 0.10f;

void setStickXWithDeadzone(ScePadAnalogStick& stick, float val) {
    // Deadzone
    if (val < -deadzone || val > deadzone)
        setStickX(stick, val);
}

void setStickYWithDeadzone(ScePadAnalogStick& stick, float val) {
    // Deadzone
    if (val < -deadzone || val > deadzone)
        setStickY(stick, val);
}

void pollPads() {
    SDL_GameControllerUpdate();
    refreshController();

    int keyCount = 0;
    const Uint8* keys = SDL_GetKeyboardState(&keyCount);

    clearState();

    if (!controller) {
        if (keys && keyCount > SDL_SCANCODE_LEFT && keys[SDL_SCANCODE_LEFT])    pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_LEFT);
        if (keys && keyCount > SDL_SCANCODE_RIGHT && keys[SDL_SCANCODE_RIGHT])   pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_RIGHT);
        if (keys && keyCount > SDL_SCANCODE_UP && keys[SDL_SCANCODE_UP])         pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_UP);
        if (keys && keyCount > SDL_SCANCODE_DOWN && keys[SDL_SCANCODE_DOWN])      pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_DOWN);
        if (keys && keyCount > SDL_SCANCODE_SPACE && keys[SDL_SCANCODE_SPACE])    pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_CROSS);
        if (keys && keyCount > SDL_SCANCODE_Z && keys[SDL_SCANCODE_Z])            pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_SQUARE);
        if (keys && keyCount > SDL_SCANCODE_X && keys[SDL_SCANCODE_X])            pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_CIRCLE);
        if (keys && keyCount > SDL_SCANCODE_C && keys[SDL_SCANCODE_C])            pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_TRIANGLE);
        if (keys && keyCount > SDL_SCANCODE_A && keys[SDL_SCANCODE_A])            setStickX(pad_state.left_stick, -1.0f);
        if (keys && keyCount > SDL_SCANCODE_D && keys[SDL_SCANCODE_D])            setStickX(pad_state.left_stick, 1.0f);
        if (keys && keyCount > SDL_SCANCODE_W && keys[SDL_SCANCODE_W])            setStickY(pad_state.left_stick, -1.0f);
        if (keys && keyCount > SDL_SCANCODE_S && keys[SDL_SCANCODE_S])            setStickY(pad_state.left_stick, 1.0f);
        if (keys && keyCount > SDL_SCANCODE_J && keys[SDL_SCANCODE_J])            setStickX(pad_state.right_stick, -1.0f);
        if (keys && keyCount > SDL_SCANCODE_L && keys[SDL_SCANCODE_L])            setStickX(pad_state.right_stick, 1.0f);
        if (keys && keyCount > SDL_SCANCODE_I && keys[SDL_SCANCODE_I])            setStickY(pad_state.right_stick, -1.0f);
        if (keys && keyCount > SDL_SCANCODE_K && keys[SDL_SCANCODE_K])            setStickY(pad_state.right_stick, 1.0f);
    }
    else {
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_START))           pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_OPTIONS);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT))       pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_LEFT);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT))      pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_RIGHT);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_UP))         pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_UP);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN))       pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_DOWN);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_A))               pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_CROSS);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_B))               pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_CIRCLE);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_X))               pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_SQUARE);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_Y))               pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_TRIANGLE);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_LEFTSHOULDER))    pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_L1);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))   pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_R1);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_LEFTSTICK))       pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_L3);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSTICK))      pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_R3);
        if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_TOUCHPAD))        pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_TOUCH_PAD);
        float left_x  = (float)SDL_GameControllerGetAxis(controller, SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_LEFTX)  / 32767.0f;
        float left_y  = (float)SDL_GameControllerGetAxis(controller, SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_LEFTY)  / 32767.0f;
        float right_x = (float)SDL_GameControllerGetAxis(controller, SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
        float right_y = (float)SDL_GameControllerGetAxis(controller, SDL_GameControllerAxis::SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        setStickXWithDeadzone(pad_state.left_stick,  left_x);
        setStickYWithDeadzone(pad_state.left_stick,  left_y);
        setStickXWithDeadzone(pad_state.right_stick, right_x);
        setStickYWithDeadzone(pad_state.right_stick, right_y);
        const float leftTrigger = std::clamp(
            static_cast<float>(SDL_GameControllerGetAxis(
                controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT)) / 32767.0f,
            0.0f, 1.0f);
        const float rightTrigger = std::clamp(
            static_cast<float>(SDL_GameControllerGetAxis(
                controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT)) / 32767.0f,
            0.0f, 1.0f);
        pad_state.analog_buttons.l2 = static_cast<u8>(leftTrigger * 255.0f);
        pad_state.analog_buttons.r2 = static_cast<u8>(rightTrigger * 255.0f);
        if (pad_state.analog_buttons.l2 > 220) pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_L2);
        if (pad_state.analog_buttons.r2 > 220) pressButton(ScePadButtonDataOffset::SCE_PAD_BUTTON_R2);
    }

    pad_state.timestamp = SDL_GetTicks64();
}

s32 PS4_FUNC scePadInit() {
    log("scePadInit()\n");
    
    // Prefer SDL's native HIDAPI path for the PS5 DualSense on Windows.
    // This hint is harmless on older SDL builds that do not implement it.
    SDL_SetHint("SDL_JOYSTICK_HIDAPI_PS5", "1");
    // Enable extended Bluetooth reports so DualSense rumble is available.
    SDL_SetHint("SDL_JOYSTICK_HIDAPI_PS5_RUMBLE", "1");

    if ((SDL_WasInit(SDL_INIT_GAMECONTROLLER) & SDL_INIT_GAMECONTROLLER) == 0) {
        if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) {
            log("SDL game controller initialization failed: %s\n",
                SDL_GetError());
        }
    }

    controller = findController();
    std::memset(&pad_state, 0, sizeof(ScePadData));
    pad_state.connected = true;
    pad_state.connected_count = 1;
    pad_state.left_stick.x = 0x80;
    pad_state.left_stick.y = 0x80;
    pad_state.right_stick.x = 0x80;
    pad_state.right_stick.y = 0x80;
    return SCE_OK;
}

bool opened = false;

s32 PS4_FUNC scePadOpen(s32 uid, s32 type, s32 idx, const ScePadOpenParam* param) {
    log("scePadOpen(uid=%d, type=%d, idx=%d, param=*%p)\n", uid, type, idx, param);

    if (uid == Libs::SceUserService::SCE_USER_SERVICE_USER_ID_INVALID)
        return Libs::SceUserService::SCE_DEVICE_SERVICE_ERROR_INVALID_USER;

    // Remote control (?)
    if (type == 16) {
        return 10;
    }

    if (opened) return SCE_PAD_ERROR_ALREADY_OPENED;
    opened = true;

    return 1;   // Handle
}

s32 PS4_FUNC scePadReadState(s32 handle, ScePadData* data) {
    log("scePadReadState(handle=%d, data=*%p)\n", handle, data);
    if (handle != 1) return SCE_PAD_ERROR_INVALID_HANDLE;

    pollPads();
    *data = pad_state;
    return SCE_OK;
}

s32 PS4_FUNC scePadRead(s32 handle, ScePadData* data, s32 num) {
    log("scePadRead(handle=%d, data=*%p, num=%d)\n", handle, data, num);
    //if (handle != 1) return SCE_PAD_ERROR_INVALID_HANDLE;

    // This implementation currently returns the latest controller snapshot.
    pollPads();
    *data = pad_state;
    return 1;
}

s32 PS4_FUNC scePadGetControllerInformation(s32 handle, ScePadControllerInformation* info) {
    log("scePadGetControllerInformation(handle=%d, info=*%p)\n", handle, info);

    info->touchpad_info.pixel_density = 1;
    info->touchpad_info.resolution.x = 1920;
    info->touchpad_info.resolution.y = 950;
    info->stick_info.deadzone_left = 1;
    info->stick_info.deadzone_right = 1;
    info->connection_type = SCE_PAD_CONNECTION_TYPE_LOCAL;
    info->connected_count = 1;
    info->connected = true;
    info->device_class = ScePadDeviceClass::SCE_PAD_DEVICE_CLASS_STANDARD;
    return SCE_OK;
}

s32 PS4_FUNC scePadSetLightBar(s32 handle, const ScePadLightBarParam* param) {
    log("scePadSetLightBar(handle=%d, param=*%p)\n", handle, param);

    if (controller && param)
        SDL_GameControllerSetLED(controller, param->r, param->g, param->b);
    return SCE_OK;
}

s32 PS4_FUNC scePadSetVibration(s32 handle, const ScePadVibrationParam* param) {
    log("scePadSetVibration(handle=%d, param=*%p)\n", handle, param);

    if (controller && param) {
        const Uint16 lowFrequency = static_cast<Uint16>(param->large_motor) * 257u;
        const Uint16 highFrequency = static_cast<Uint16>(param->small_motor) * 257u;
        SDL_GameControllerRumble(controller, lowFrequency, highFrequency,
                                 SDL_MAX_UINT32);
    }
    return SCE_OK;
}

}   // End namespace PS4::OS::Libs::ScePad