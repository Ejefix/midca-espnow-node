#pragma once

/*
 * app — the integration layer of the ESP-NOW node.
 *
 * Wires together the auxiliary components (button, status LED, Ed25519
 * manufacturer check) around the main one (ESP-NOW). Everything runs in one
 * application task pinned to the core given to start().
 */
namespace app
{
    /*
     * start — create the node task on the given core (0 or 1).
     *
     * The task brings up the LED on the same core, runs the manufacturer check,
     * starts ESP-NOW and then loops forever. ESP-NOW creates its own tasks on
     * the current core, so they inherit the same core as well.
     *
     * Returns false for an invalid core or if the task could not be created.
     */
    bool start(int core = 0);
} // namespace app
