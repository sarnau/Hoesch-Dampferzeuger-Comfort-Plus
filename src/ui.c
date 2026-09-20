/* ui.c - keys, screens and the editors.
 *
 * Ui_Dispatch runs once per 25 ms pass and hands off to whichever screen is
 * selected. The normal screen is the only one that runs the whole handler
 * chain; every other state is a modal editor that owns the keyboard until it
 * returns to UiState_Normal.
 *
 * Timings, all against KeyHoldCount at 25 ms per pass:
 *      41 passes    ~1 s    fast-repeat onset
 *      80 passes     2 s    Automatik long press, and the service combination
 *     200 passes     5 s    fragrance auto-save
 *     600 passes    15 s    clock and setpoint edit timeout
 * All four match figures stated in the manual.
 */

#include "dgplus.h"

#define REPEAT_ONSET        41
#define REPEAT_INTERVAL     11
#define LONGPRESS_2S        80
#define AUTOSAVE_5S         200
#define EDIT_TIMEOUT_15S    600

#define ABLUFT_RUNON_STEAM  0x1C20  /* 7200 passes = 3 min */
#define ABLUFT_RUNON_IDLE   0x5DC0  /* 24000 passes = 10 min */

void Ui_Dispatch(void)
{
    if (In_ServiceModeSelected) {
        Service_MenuStateMachine();
        return;
    }

    /* leaving service mode resets the service menu's own state */
    ToggleHelper_Result = 0;
    ToggleHelper_CountA = 0;
    ToggleHelper_CountB = 0;
    ServiceMenuIndex    = 0;

    if (UiState == UiState_ErrorDisplay) {
        Error_DisplayAndAck();
        return;
    }

    switch (UiState) {
    case UiState_Normal:
        Key_Automatik_ShortPress();
        Auto_EvaluateSchedule();
        Key_Abluft_AndFanRunOn();
        Key_Licht_AndLightTimeout();
        FragrancePump_DoseTimer();
        Option_HashKeyTogglesP4_2();
        Key_TopLevelMenu();
        Panel_BuildIndicatorFlags();
        break;

    case UiState_ClockEdit:       Clock_Edit();                 break;
    case UiState_SetpointEdit:    Setpoint_Edit();              break;
    case UiState_ProgrammeEdit:   Prog_DriveMatrixAndDispatch();break;
    case UiState_FragranceAmount: Fragrance_AmountEdit();       break;
    case UiState_DuftScreen:      Key_Duft();                   break;
    case UiState_LoadingDefaults: NVRAM_LoadFactoryDefaults();  break;
    default:                                                    break;
    }
}

/* Auto-repeat: nothing for the first second, then one tick every 11 passes.
 * The result is left in the shared scratch bit for the caller to test. */
void Key_FastRepeatTick(void)
{
    if (KeyHoldCount < REPEAT_ONSET) {
        Scratch_Bool       = 0;
        KeyRepeat_SubCount = 0;
    } else {
        KeyRepeat_SubCount++;
        if (KeyRepeat_SubCount < REPEAT_INTERVAL) {
            Scratch_Bool = 0;
        } else {
            Scratch_Bool       = 1;
            KeyRepeat_SubCount = 0;
        }
    }
}

/* A SHORT press of Automatik toggles automatic mode; a long press is left for
 * Key_TopLevelMenu to turn into "enter programming". The decision is taken on
 * RELEASE, which is why the hold counter is examined only then.
 *
 * Automatic mode cannot be entered while steam is already running manually. */
void Key_Automatik_ShortPress(void)
{
    if (Keys == KEY_AUTOMATIK)          /* held, no edge */
        AutoKeyHold++;

    if (Keys == KEY_EDGE &&             /* edge with nothing pressed = release */
        AutoKeyHold < LONGPRESS_2S && AutoKeyHold >= 1) {

        AutoKeyHold = 0;

        if (Nvram_AutoModeFlag == 1) {
            Nvram_AutoModeFlag    = 0;
            Nvram_AutoModeFlagInv = 1;
            SteamDemand = 0;
            Want_Abluft = 0;
        } else if (SteamDemand != 1) {
            Nvram_AutoModeFlag    = 1;
            Nvram_AutoModeFlagInv = 0;
        }
    }

    if (Keys == KEY_NONE)
        AutoKeyHold = 0;
}

void Key_Automatik_EnterProgramming(void)
{
    Prog_EditIndex  = 1;
    Prog_EditStep   = 1;
    Prog_TimeFloor  = 0;
    UiState         = UiState_ProgrammeEdit;
}

/* The Abluft key toggles the fan, but the fan also runs on by itself:
 *  - while steam is being made, for 3 minutes from when it started
 *  - after steam stops, for 10 minutes
 * Near the end of the 10 minute run-on it trips Light_TimerB, which is how the
 * light is turned off at the end of a session. */
void Key_Abluft_AndFanRunOn(void)
{
    if (RunMode == 1) {                 /* factory test: park the timers */
        AbluftRunOnB = ABLUFT_RUNON_IDLE;
        AbluftRunOnA = 0;
    }

    if (Keys == (KEY_EDGE | KEY_ABLUFT)) {
        if (Req_P4_5_Abluft_On) {
            Want_Abluft  = 0;
            AbluftRunOnA = ABLUFT_RUNON_STEAM + 1;
            AbluftRunOnB = ABLUFT_RUNON_IDLE + 1;
        } else {
            Want_Abluft  = 1;
            AbluftRunOnA = 0;
            AbluftRunOnB = 0;
        }
        return;
    }

    if (Req_P4_6_Steam_On) {
        if (AbluftRunOnA < ABLUFT_RUNON_STEAM) {
            AbluftRunOnA++;
            Want_Abluft = 1;
        } else {
            Want_Abluft = 0;
        }
        AbluftRunOnB = 0;
        return;
    }

    if (AbluftRunOnB < ABLUFT_RUNON_IDLE) {
        AbluftRunOnB++;
        Want_Abluft = 1;
        if (AbluftRunOnB == ABLUFT_RUNON_IDLE - 2 ||
            AbluftRunOnB == ABLUFT_RUNON_IDLE - 1)
            Light_TimerB = 1;
    } else {
        Want_Abluft = 0;
    }

    AbluftRunOnA = 0;
}

/* The light key toggles the lamp. On top of that, in automatic mode the light
 * is forced off once when steam starts (Light_TimerA) and once when the fan
 * run-on ends (Light_TimerB) - both are one-shots, cleared as soon as their
 * condition no longer holds. */
void Key_Licht_AndLightTimeout(void)
{
    if (Light_TimerA == 0 && Nvram_AutoModeFlag == 1 && SteamDemand) {
        Light_TimerA            = 1;
        Want_Light_Panel        = 0;
        In_ExtLightSwitchToggle = 1;
    }
    if (Nvram_AutoModeFlag == 0 || SteamDemand != 1)
        Light_TimerA = 0;

    if (Light_TimerB == 1 && Nvram_AutoModeFlag == 1) {
        Want_Light_Panel        = 0;
        In_ExtLightSwitchToggle = 0;
    }
    if (Nvram_AutoModeFlag == 0 || SteamDemand == 1 || Want_Abluft)
        Light_TimerB = 0;

    if (Keys == (KEY_EDGE | KEY_LICHT))
        Want_Light_Panel = !Want_Light_Panel;
}

/* The Duft screen: held down it shows a priming display and runs the pump
 * directly; released it goes back to the normal screen. */
void Key_Duft(void)
{
    if (Keys == KEY_DUFT) {             /* still held */
        DuftScreenActive = 1;
        DispValue        = 1;
        ScreenNum        = ScreenNum_ValueBlink;
        Led_Duft         = 1;
    }

    if (Keys == KEY_NONE) {
        DuftScreenActive      = 0;
        UiState               = UiState_Normal;
        Prog_FragranceEnabled = 0;
    }
}

void Key_Duft_BeginAmountEdit(void)
{
    UiState = UiState_DuftScreen;
}

void Setpoint_BeginEdit(void)
{
    Setpoint_EditBuf = Nvram_Setpoint;
    UiState          = UiState_SetpointEdit;
}

/* UiState_ErrorDisplay. Shows the code as F:nn; '#' acknowledges it. */
void Error_DisplayAndAck(void)
{
    DispValue = ErrorCode;
    ScreenNum = ScreenNum_Fault;

    if (Keys == (KEY_EDGE | KEY_RAUTE)) {
        ErrorCode          = 0;
        UiState            = UiState_Normal;
        RauteLedFlashTimer = 40;        /* 1 s acknowledgement flash */
    }
}

/* ------------------------------------------------------------------------
 * Clock editor - UiState_ClockEdit
 *
 * The left arrow adds an hour, the right arrow adds a minute. Both repeat
 * when held. '#' saves and returns; 15 s of inactivity returns without
 * saving. Everything falls through the same tail, which wraps at midnight and
 * repaints.
 */

/* Adding a minute must not roll into the next hour, so the hour is compared
 * before and after and 60 subtracted back if it changed. Minutes therefore
 * wrap 59 -> 00 within the hour being edited. */
static void Clock_AddMinute(void)
{
    unsigned char hourBefore, hourAfter;

    hourBefore = Clock_EditBuf / 60;
    Clock_EditBuf++;
    hourAfter  = Clock_EditBuf / 60;

    if (hourAfter > hourBefore)
        Clock_EditBuf -= 60;
}

void Clock_WrapAndShow(void)
{
    if (Clock_EditBuf >= 1440)
        Clock_EditBuf -= 1440;

    DispValue   = Clock_EditBuf;
    ScreenNum   = ScreenNum_ClockBlink;
    Led_Uhrzeit = Tick_1Hz_Blink;
}

void Clock_PlusHour(void)
{
    Clock_EditBuf += 60;
    Clock_WrapAndShow();
}

void Clock_PlusMinute(void)
{
    Clock_AddMinute();
    Clock_WrapAndShow();
}

void Clock_Save(void)
{
    RTC_SetTimeOfDay(Clock_EditBuf, 0);
    RauteLedFlashTimer = 40;
    UiState            = UiState_Normal;
    Clock_WrapAndShow();
}

void Clock_Edit(void)
{
    switch (Keys) {

    case KEY_EDGE | KEY_UP:                 /* first press: +1 hour */
        Clock_PlusHour();
        break;

    case KEY_EDGE | KEY_DOWN:               /* first press: +1 minute */
        Clock_PlusMinute();
        break;

    case KEY_EDGE | KEY_RAUTE:
        Clock_Save();
        break;

    case KEY_UP:                            /* held: repeat the hour */
        Key_FastRepeatTick();
        if (Scratch_Bool)
            Clock_EditBuf += 60;
        Clock_WrapAndShow();
        break;

    case KEY_DOWN:                          /* held: repeat the minute */
        Key_FastRepeatTick();
        if (Scratch_Bool)
            Clock_AddMinute();
        Clock_WrapAndShow();
        break;

    case KEY_NONE:                          /* nothing pressed: time out */
        if (KeyHoldCount > EDIT_TIMEOUT_15S)
            UiState = UiState_Normal;
        Clock_WrapAndShow();
        break;

    default:
        Clock_WrapAndShow();
        break;
    }
}

/* ------------------------------------------------------------------------
 * Setpoint editor - UiState_SetpointEdit
 *
 * Same shape as the clock editor: arrows step by 0.5 C and repeat, '#' saves,
 * 15 s of inactivity returns without saving, and everything falls through one
 * tail that clamps and repaints.
 */

#define SETPOINT_STEP   5       /* 0.5 C */
#define SETPOINT_MAX    550     /* 55.0 C */
#define SETPOINT_MIN    100     /* 10.0 C */

/* NOTE the editor's range is NARROWER than the one NVRAM_ValidateAll accepts,
 * which is 100..700. A setpoint above 55.0 C is considered valid if it is
 * already stored but cannot be reached from the panel. */
static void Setpoint_ClampAndShow(void)
{
    if (Setpoint_EditBuf >= SETPOINT_MAX)
        Setpoint_EditBuf = SETPOINT_MAX;
    if (Setpoint_EditBuf <= SETPOINT_MIN)
        Setpoint_EditBuf = SETPOINT_MIN;

    DispValue      = Setpoint_EditBuf;
    ScreenNum      = ScreenNum_TemperatureBlink;
    Led_Temperatur = Tick_1Hz_Blink;
}

void Setpoint_Edit(void)
{
    switch (Keys) {

    case KEY_EDGE | KEY_UP:
        Setpoint_EditBuf += SETPOINT_STEP;
        break;

    case KEY_EDGE | KEY_DOWN:
        Setpoint_EditBuf -= SETPOINT_STEP;
        break;

    case KEY_EDGE | KEY_RAUTE:
        Nvram_Setpoint     = Setpoint_EditBuf;
        RauteLedFlashTimer = 40;
        UiState            = UiState_Normal;
        break;

    case KEY_UP:
        Key_FastRepeatTick();
        if (Scratch_Bool)
            Setpoint_EditBuf += SETPOINT_STEP;
        break;

    case KEY_DOWN:
        Key_FastRepeatTick();
        if (Scratch_Bool)
            Setpoint_EditBuf -= SETPOINT_STEP;
        break;

    case KEY_NONE:
        if (KeyHoldCount > EDIT_TIMEOUT_15S)
            UiState = UiState_Normal;
        break;

    default:
        break;
    }

    Setpoint_ClampAndShow();
}
