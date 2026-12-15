# Battle inputs and outputs

The player sets up the team before combat. Once combat starts, the two sides resolve automatically and the player can control playback speed and inspect enemy builds. This inventory covers the handoff from Craft and Battle Select, what the battle needs to run, what the player sees, and what passes to Loot or Game Over.

**Status.** **Specified** comes from the game spec or the latest design decision. **Prototype** describes current behavior. **Proposed** is a candidate for review. **Open** marks a decision still needed. The row IDs are reference points for edits and feature ideas.

## 1. Player input before combat

| ID | Input | Effect | Status |
| --- | --- | --- | --- |
| U1 | Choose a character | Supplies the character identity and any defined bonuses or pre-battle powers. | Specified. The prototype shares one starter loadout across characters. |
| U2 | Set the active team and formation in Craft | Move pets between team and reserve and reorder active slots. Formation can contain gaps. Slot order feeds front-line targeting. | Specified. How gaps behave when combat starts is open. |
| U3 | Build pet boards and equip trinkets in Craft | Set the resource in each socket and the equipped trinket on each pet. | Specified |
| U4 | Select one of three battle offers and inspect its enemies | Show lineup, stats, previewed drops, and lists of distinct triggers and outcomes. Enemy layouts, resource counts, and trigger-to-outcome pairings stay hidden. | Specified |
| U5 | Return to Craft | Allow loadout and formation edits. Preserve the current area's battle offers. | Specified |
| U6 | Use a character power or a one-time item before combat | Pass the chosen action, any required target, and its effects into the starting battle state. | Open. Decide which actions exist, where they are used, and when costs are committed. |
| U7 | Confirm the selected encounter with **Enter Battle**, then press **Fight** | Enter the arena with the build locked and playback stopped. Inspect either side, then press Fight in the header to begin combat at Normal speed. The round number takes its place. | Implemented. Placement of U6 is open. |

### Player controls during combat

| ID | Input | Effect | Status |
| --- | --- | --- | --- |
| U8 | Change play speed | **Stopped** holds the current action and queue. **Slow**, **Normal**, and **Fast** apply progressively shorter intervals between individual outcome resolutions. **Fastest** removes the interval. The player can switch settings during an active chain. | Specified. Interval values, initial speed, and control placement are open. |
| U9 | Click a pet or enemy | Inspect its full tile grid and installed resources. Hover a socket to read its effect and current tile energy, including while Stopped. | Implemented |

Round starts, attacks, targeting, and tile activations run automatically. The existing global **P** menu opens the pause scene. **Stopped** holds combat playback on the battlefield so the player can still inspect enemies.

## 2. Data inputs to the battle

| ID | Data | What the battle needs | Status |
| --- | --- | --- | --- |
| I1 | Encounter and run context | Area, chosen battle offer, and enemy lineup. The same Battle scene is intended to handle regular fights, bosses, special encounters, and fights against past pets. | Specified. Encounter-specific modifiers and rules are open. |
| I2 | Active player formation | Pet identity, ordered slots and gaps, team capacity, and each active pet's current and max HP, attack, and defence. Reserve pets sit out the fight and are eligible for recovery afterward. | Specified |
| I3 | Player engines | Each pet's footprint, occupied and empty grid cells, ordered sockets, installed resource IDs, and equipped trinket. | Specified |
| I4 | Enemy formation and engines | Enemy identity and lineup order, current and max HP, attack, defence, and the full grid and socket contents. The prototype generates one to five enemies per offer. Each grows an orthogonally connected board of one to four tiles. Relay Right requires a neighbouring tile to the right. | Implemented |
| I5 | Effect definitions | Each resource's trigger condition or outcome, target rule, direction or range where relevant, effect magnitude, energy cost, and optional round-limit flag. Also includes defined trinket, character, and encounter effects. | Specified in principle. The prototype catalogue contains names, roles, and descriptions. Which resources get the round-limit flag is open. |
| I6 | Pre-battle changes | Resolved changes to starting HP, stats, formation, statuses, or other state from any approved powers or items. Record any item or charge spent where applicable. | Open. Depends on U6. |
| I7 | Reward data | Per-enemy previewed drops and hidden bonus, preserving duplicate items and their source enemy. Both are already stored on the selected offer in the prototype. | Specified |
| I8 | Visual references | Pet shapes and resource symbols from Craft, shared heart/sword/shield icons, and enemy appearance from Battle Select. Current enemy placeholders use a visual seed and triangle count. | Prototype / specified visual references |
| I9 | Randomness during combat | A random source and initial seed if attacks or effects roll chances, with a rule for when those rolls occur. Enemy offers already use randomness during generation. | Open. Depends on the effects in I5. |
| I10 | Current play speed | The selected setting and its interval. Stopped holds advancement independently of the timed settings. | Specified. Exact interval values and whether the setting persists between battles are open. |

## 3. Rules the simulation consumes

| ID | Rule | Specified behavior and decisions needed |
| --- | --- | --- |
| R1 | Round and phase order | Player phase, then enemy phase, then the next round. Queue First Light for one surviving unit at a time in formation order. Finish its outcomes, impacts, and reactions from either side before queuing the next unit. Reactions use the same battle queue and leave the reacting unit's scheduled turn available. Attacks come from outcomes and Frenzy. |
| R2 | Targeting and formation | Strike and Frenzy favor the frontmost opponent. Effects can specify another target. When the front pet falls, the next pet advances. Define tie-breaking, empty slots, invalid targets, and what happens when a queued target falls before resolution. |
| R3 | Stats and outcomes | HP and shield belong to the whole pet. Shield is a spendable pool. Incoming damage spends one shield per point blocked, up to the amount of shield available. Excess damage reduces HP. Shield-granting effects add to the pool. Shield bypass, healing limits, effect stacking, duration, and defeat timing are open. |
| R4 | Event listening | One event queues one activation per matching trigger socket, including duplicate resources. The prototype scans tiles row by row and sockets in order. Recoil matches a hit the unit survives even if shield absorbs the entire hit. |
| R5 | Direct tile activation | Effects may target relative positions, including diagonals, and can bypass normal triggers. The active tile finishes outcomes in socket order before the next queued activation runs. The queue is first in, first out. Empty or out-of-bounds targets do nothing by default. |
| R6 | Energy and chain limits | Tile energy resets to 100 each round. A started activation completes all its outcomes and may take energy below zero. A depleted tile cannot activate again until it gains energy. Define the exact counting and stopping behavior for the per-pet activation safeguard. |
| R7 | Exceptional tile effects | Stun, suppression, redirection, sacrifice, and cloning are possibilities. Decide which ship first and how they affect pending activations, duration, and post-battle persistence. |
| R8 | Battle end | All enemies defeated means victory. All active player pets defeated means defeat. Define when to check for an end during a chain, what happens if both sides fall together, and how to handle a fight where neither side can finish the other. |
| R9 | Outcome pacing | Resolve triggers and outcomes in activation and socket order. A stat impact takes one playback interval and applies its effect and resulting triggers on arrival. Fast starts at its base rate on entry and gets 10% faster every 25 trigger or outcome pops, including for gold-cube flights. Fastest skips the waits. |
| R10 | Bloodlust resource cutoff | Bloodlust begins at the start of round 15. Flagged healing and shield-generation resources can contribute through round 14 and stop from round 15 onward. The flag is checked per resource so other eligible outcomes on the same tile can still run. This rule is independent of tile energy and the per-round activation safeguard. Existing HP and shield carry forward at the cutoff. Decide which resources get the flag and whether disabled outcomes need explicit feedback. |
| R11 | Frenzy attack damage | Frenzy begins at the start of round 10 and stays active for the rest of the battle, including Bloodlust. Each resolved outcome pop deals 1 additional attack damage to the opposing side's frontmost surviving unit. Decide where the extra damage lands in the outcome sequence and how to handle rounds with zero pops. |

## 4. Battle outputs during play

The visual column describes what a player could see. The data column describes what the simulation needs to report for the scene to show it in the correct order.

| ID | Moment | Data output | Visual output | Status |
| --- | --- | --- | --- | --- |
| B1 | Battle opens | Starting formation for both sides, visible combat stats, and any pre-battle effects already applied. | Side-view arena, player pets and their boards on the left, enemies on the right. The mockup suggests a roughly 60/40 split. | Specified / mockup |
| B2 | Round or phase changes | Current round number, phase boundary, and whether Frenzy and Bloodlust are active. | Show the current round number and change the arena background colour when Frenzy begins. | Background colour and how to signal the Bloodlust cutoff are open. |
| B3 | A pet or enemy acts | Ordered record of acting unit, action, and actual target or targets. | Indicate the actor and the target of attacks, heals, buffs, or other effects. | Proposed |
| B4 | A tile fires or chains | Acting unit and pending trigger or outcome icons in resolution order. When an event trigger pops, its eligible outcomes replace it in the queue. | Append new icons at the top. Pop the oldest icon nearest the unit and emit a short burst in its resource colour. The top can extend above the screen. | Implemented for the starter resources. |
| B5 | Stats or statuses change | Pending impact with source, recipient, effect, and amount. On arrival, apply the effect, spending shield before HP for incoming damage. | Send a gold cube toward the recipient. Flash its background border and show signed, fading numbers at the HP and shield values that changed. | Implemented for attacks, healing, and shield grants. |
| B6 | An outcome resolves without an effect | The attempted outcome and its reason, such as full HP, zero attack, or no tile in a Relay's direction. | Give its popping icon a red frame and show the reason in the action readout. | Implemented. |
| B7 | A unit falls and formation advances | The defeated unit and the next surviving front unit. Unit identities and Craft slots are retained. | Flash the defeated unit's position on impact. If the front unit falls, slide its surviving formation forward to the old front position. | Implemented |
| B8 | Playback changes speed | Selected speed, pending outcome position, and ordered resolutions. | Show the selected setting. In Stopped, keep pending icons and current stats on screen. At Fastest, resolve without an imposed wait for each icon. | Specified. Detailed animation behavior at each speed is deferred. |
| B9 | An enemy is inspected | Enemy footprint, occupied cells, and exact socket contents in order, including repeated resources and trigger-to-outcome placement. | Show the enemy's full tile set in a readable board view, with resource names and effects available. | Full build reveal specified. Presentation details are open. |
| B10 | A tile is inspected | Current tile energy, its per-round baseline, and the exact socket being resolved. | Resource backdrops drain with tile energy, dim at zero, and flash at the active socket. Hovering shows current tile energy out of 100. | Implemented |

## 5. Result and downstream outputs

| ID | Output | Data and destination | What the player sees | Status |
| --- | --- | --- | --- | --- |
| O1 | Outcome | Victory or defeat and the next scene. Victory goes to Loot, defeat goes to Game Over. | The final battlefield state and/or a result cue before the next scene. | Destinations specified. Result cue and transition timing open. |
| O2 | Loot on victory | Award previewed drops and hidden bonuses once. Add them to inventory and pass them to Loot grouped by enemy and reward type. Defeat awards no battle loot. | The Loot screen lists previewed and bonus rewards by enemy. | Specified and exercised by the prototype win button. |
| O3 | Pet recovery | On victory, revive defeated pets and restore active and reserve pets to full HP. Starting a new area also restores full HP. | Loot or later screens can show the recovered team where relevant. | Recovery specified. Where to show it is open. |
| O4 | Battle-only changes or persistent effects | Feed temporary stats, statuses, energy, and formation changes into the final battle state. Decide what carries back into the run, including any effects explicitly intended to change a pet or tile permanently. | Surface persistent changes where the player can see them after combat. | Open |
| O5 | Run and encounter follow-up | Pass along any boss progression, unlock conditions, or special encounter results if those features require battle data. | Relevant follow-up screen or unlock feedback. | Open |
| O6 | Optional battle record | Decide whether a result needs round count, damage or healing totals, source-by-source statistics, or enough ordered events and starting data for a replay. | A summary, log, or replay only if included in the design. | Open |

## References

- [Game concept spec](rogu_spec.md), especially sections 5, 7–10, and 11–13
- [Battle mockup](battle_scene.png)
- [Architecture](ARCHITECTURE.md), including the boundary between game state, activation queue, render snapshot, and scene
- [Current combat data and outcome handling](../src/game/game_state.h) and [Battle scene](../src/scenes/battle_scene.cpp)
