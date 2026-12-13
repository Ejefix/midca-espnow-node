#pragma once

#include "app_result.h"
#include "button_api.h"
#include "ed25519_api.h"
#include "espnow_api.h"
#include "led_api.h" // LedPattern, LedInitResult, LedResult

/*
 * node_error_blink.h — every error of the MIDCA component family that the node
 * can hit, and the blink code used to show it.
 *
 * A code is read in two parts:
 *
 *   LONG blinks  — the subsystem;
 *   SHORT blinks — the reason inside that subsystem.
 *
 * Always red, brightness 50 %, priority Five (nothing overrides the alert),
 * durationMs == 0 (keeps blinking until reset). Example: 4 long + 2 short
 * means "ESP-NOW -> WifiNetifFailed".
 *
 *   1 long  — the node itself   (core, task)
 *   2 long  — LED
 *   3 long  — BUTTON
 *   4 long  — ESP-NOW
 *   5 long  — Ed25519
 *   6 long  — VOICE (reserved, the node has no voice component)
 *
 * The tables and the code that maps a value to its pattern live in
 * node_error_blink.cpp: callers only pass the error value and get a LedPattern.
 *
 * Normal states are NOT errors and are deliberately not here: see
 * node_state_blink.h.
 */

/* Find the blink pattern for an error; LedColor::Off when there is no code (Ok). */
LedPattern nodeBlinkFor(AppResult error);
LedPattern nodeBlinkFor(LedInitResult error);
LedPattern nodeBlinkFor(LedResult error);
LedPattern nodeBlinkFor(ButtonInitResult error);
LedPattern nodeBlinkFor(EspNowInitResult error);
LedPattern nodeBlinkFor(Ed25519Result error);
