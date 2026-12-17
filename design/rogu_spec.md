# Game Concept Spec Sheet

**Status:** Living early-design specification  
**Last updated:** 9 December 2026
**Scope:** Core construction, resource management, progression, team formation, characters and combat. Confirmed decisions are separated from tentative ideas and unresolved questions.

## 1. Core Concept

The game is a roguelike auto-battler built around constructing programmable combat engines from modular resources and tiles, arranging those engines on uniquely shaped pets, and combining pets into a team.

Pets are both **combatants** and **physical platforms for engine construction**. Their innate stats give them individual combat characteristics, while their grid shape and capacity determine what kind of engine can be built on them.

The player also manages a limited supply of resources between encounters, chooses a route through each area, and prepares their team before automated turn-based battles.

### Core hierarchy

**Resources → Tiles → Pets → Team**

- **Resources** provide individual triggers and outcomes.
- **Tiles** combine resources into programmable units.
- **Pets** provide spatial layouts for tiles and act as combatants.
- **Team** combines multiple pets, their engines, their formation positions and potentially team-wide effects.
- **Character** owns the pets and determines character-specific bonuses and available pre-battle actions.

## 2. Resources, Tiles and Storage

### Resources

Resources are the component-level building blocks used to construct tiles. There are two resource types:

1. **Triggers** define when a tile activates.
2. **Outcomes** define what happens when a tile activates.

Targets are defined by outcome resources rather than by a separate targeting resource type. For example, an outcome can specify attacking the front enemy or directly triggering the tile above.

- Resources are acquired throughout an area, including from events and battle rewards. Battle rewards include previewed drops from the enemies’ equipped resources and a hidden bonus from the resource catalogue.
- Resources collected during an area are gathered before the player makes their final selection of what to retain.
- At the end-of-area well, the player chooses which resources to bring to the craft zone to keep, subject to the bucket's capacity.
- Resources are the only inventory category stored in the well bucket.
- Resources stored at the craft zone are kept there, making them permanent loot the player can toy with.

### Tiles

- A tile can contain up to **four resource sockets**.
- All four sockets are interchangeable; there are no fixed socket roles.
- Any combination of trigger and outcome resources can be placed on a tile.
- Each matching trigger socket queues one activation. Two copies of the same trigger can both activate on the same event.
- Multiple outcomes all execute when the tile activates.
- Outcomes execute in socket order.
- Tiles are the primary programmable units of a pet's engine.
- A tile can be directly activated by another tile even if its own trigger conditions have not occurred.
- Tiles belong to the pet's board. Each tile can hold resources or have all four sockets empty.

### Tile recycling

- A tile containing only common resources can be recycled freely, returning its resources and leaving its sockets empty.
- A tile containing rare resources requires a special event to recycle. (Getting a one time token to use when crafting)
- Tile contents can be rearranged during Craft, subject to recycling rules. The build locks in when a battle route is confirmed.

## 3. The Well Bucket

The well bucket is a central resource-management mechanic and a thematic part of the game's identity.

Players can collect many resources during an area, but cannot bring all of them forward. At the well, they choose which resources are worth keeping for the next craft phase.

- The bucket has limited capacity. **16 resources** is an example capacity, not necessarily a final value.
- Players choose what to retain after collecting the area's available resources, rather than having to make a keep/discard decision after every individual drop.
- The selection matters because many resources may be useful in isolation but may not fit the player's current build or plans.
- The bucket's contents determine which resources are available for crafting in the next area.
- Capacity may be affected by future upgrades or mechanics, if designed.

The well's theme is that it brings up what the player needs to survive, but its limited capacity forces meaningful choices.

### Separate storage categories

| Category | Storage |
|---|---|
| Resources | Well bucket |
| Trinkets | Separate trinket storage |
| Consumable player items | Separate consumable storage |

Trinkets and consumable player items have their own storage. Tiles stay on the pet's board.

## 4. Pet Construction and Grid Layout

### Grid shape and size

- Each pet has a defined square-grid footprint. Each position in that footprint is a tile with four sockets.
- Pets can differ in dimensions, footprint, shape and available tile space.
- The footprint can omit positions in the surrounding grid. A tile within the footprint can have empty resource sockets.
- Grid capacity has no universal hard maximum; items, events and other effects may add space.

### Capacity and rarity

Pet rarity is associated with typical construction capacity:

| Rarity | Average grid capacity |
|---|---:|
| Common | 5 cells |
| Rare | 10 cells |

These are averages rather than fixed values. Individual pets may differ.

### Resource placement

- The player arranges resources across the pet's tiles. Which resources are on neighboring tiles determines which effects can form useful chains.
- Dropping onto an empty socket places the resource directly. When the target socket is occupied and the tile has room, shift the intervening resources toward the nearest empty socket in socket order. The dragged resource takes the targeted socket, and the other resources keep their relative order.
- Preview shifts during a drag and apply them on drop. When a tile is full, outline the hovered resource in red to preview replacement. Dropping there replaces that resource and returns it to inventory.
- Dragging an installed resource off the tiles and releasing it returns it to inventory.

### First Craft prototype

- All characters start with the same single pet and starting resources. The pet itself is a 2×2 board of four black tiles. Some sockets contain preinstalled resources so the pet and the resources can also be previewed together on the wardrobe's right door.
- Generate the board from the pet's footprint. Each tile has four inset sockets. Empty sockets are black and turn grey on hover or selection. Installed resources show their symbols. The idle black fill can share the tile surface, with highlights drawn only when needed. Every socket retains its hit area.
- Give resource triggers a pointed frame and outcomes a rounded frame in inventory and on the editable board. Resource symbols identify individual effects. Greyscale common resources and coloured rare resources are deferred.
- Drag resources from the inventory onto sockets. Hovering over a resource shows its name and description in the Craft UI, including when the resource is installed in a tile.
- Open Craft on the team formation. Click a team pet to zoom into its socket board within the same workspace. The X control zooms back to the formation.
- Use the shared heart, sword, and shield icons for health, attack, and defence in Craft, Battle Select, and Battle. Craft shows a single full-health value.
- Use Resources, Pets, and Trinkets inventory tabs. The Pets tab holds reserves. Drag pets between the reserve and the team or drag across the team to change formation order. An occupied slot swaps pets when the team is at capacity. Size the formation to show additional slots when capacity grows.
- Drag a trinket onto a team pet or its slot on the socket board. Drag an equipped trinket back into the Trinkets tab to store it. The prototype gives every character one Top Hat to try equipping and unequipping.
- Tile inspection is a later interaction. Clicking a tile can bring it forward and zoom it in for a close-up.
- Frame the pet workspace with the dark grey border shown in the Craft mockup. Build a ring from paired outer and inner points, with each pair connected to its neighbors by two triangles. Anchor the outer rim and give the inner points small, smoothly changing offsets. Use subtle variations in grey across the triangles. The border is decorative and the control hit areas stay fixed.
- The first prototype initializes the shared starting loadout and supports resource placement. Resource effects stay inactive while the crafting state and interactions are built.
- `GameState` owns the pet, tiles, and resources. An occupied socket can hold a resource instance with a stable `ResourceId`. The content registry maps that ID to its name and description. Presentation uses the same ID to look up a shared visual such as a texture or mesh. Texture handles and draw calls belong to presentation.

## 5. Tile Connections and Activation

The grid defines spatial relationships between tiles, but tiles do not need to be physically connected in order to function.

### Resource roles and tile behaviour

- **Triggers** define when a tile activates.
- **Outcomes** define what happens when a tile activates.
- A tile has up to four interchangeable resource sockets and can contain any combination of triggers and outcomes. (including less than four)
- Every matching trigger socket queues a separate activation. For example, two First Light sockets queue two activations at the start of the unit's phase. A tile with First Light and Recoil can activate from either event.
- All outcomes on an activation execute, in socket order.
- Outcome resources define their own targets. Targeting is not a separate resource category.

### Directional activation

- Tile effects can refer to other tiles by relative position.
- Triggers and directional references can include diagonal positions.
- The surrounding eight grid positions are relevant: up, down, left, right and the four diagonals.
- Example: an outcome might say **“trigger the tile to the left.”**
- Placement matters because the same collection of tiles can behave differently depending on their arrangement.

### Long-range and group activation

- Long-range and group targeting are specified by the relevant **outcome resource**.
- If an outcome does not specify a target rule, its default targeting is **nearest + frontmost**.
- Rare resources or tiles may provide unusual targeting rules and enable more distant or group activations.

### Event listening versus direct activation

Two mechanisms should remain conceptually distinct:

1. **Event listening:** A tile activates when one of its specified trigger events occurs, potentially regardless of where that event happens.
2. **Direct tile activation:** An outcome explicitly triggers another tile, such as a tile in a specified relative position.

Direct activation bypasses the target tile's normal trigger conditions. The target tile activates even if none of its own triggers occurred. A tile is allowed to trigger itself.

### Queued activation and chains

- Directly triggered tiles are added to an activation queue rather than executing immediately.
- The queue is **first in, first out (FIFO)**.
- The currently executing tile finishes all of its outcomes, in socket order, before the next queued tile executes.
- If multiple tiles are triggered, they are queued in the order in which they were triggered.
- Tiles triggered by queued activations are added to the end of the queue.
- A tile can be queued and activated multiple times in the same turn; each queued activation is a separate activation.

### Empty and out-of-bounds targets

- If an activation targets an empty grid cell or a position outside the pet's grid, nothing happens by default.
- A tile or effect may have a special trigger or rule that changes this behaviour.

### Energy

- Each tile has a normal per-turn energy value of **100**.
- Each executed outcome costs **1 energy** from the tile executing it. Some outcomes may cost more than 1.
- An activation executes all of its outcomes, even if doing so takes the tile's energy below zero. Outcomes are not partially skipped because the tile cannot afford the entire activation.
- Once a tile's energy is depleted (zero or below), it cannot activate again unless energy is restored to it.
- Energy can be transferred between tiles through outcome resources. An energy-transfer outcome costs the source tile 1 energy and restores 1 energy to the target tile.
- Energy is redistributed rather than generated: an energy-transfer outcome does not create net energy.
- A tile can temporarily exceed 100 energy through energy transfers. This overflow is allowed during the turn.
- Each tile's energy resets to 100 at the beginning of each new turn.
- Each pet also has a global per-turn trigger/activation safeguard equal to **10 times the pet's total tile energy**. This is intended to stop runaway or infinite activation chains while still allowing unusually large chains to produce a substantial payoff. The exact counting convention for this safeguard remains to be specified.

## 6. Pet Identity and Discovery

Pets are found entities with unique physical layouts.

A pet's identity comes from:
- Its grid dimensions, shape and construction capacity.
- Its innate combat stats.
- Potentially, its initial tiles or trinkets when discovered.

Pets may be found with preloaded tiles or trinkets. This can make a found pet feel distinctive and give it an immediately interesting starting build.

However:
- Tiles and trinkets are not exclusive to a particular pet.
- A pet's starting contents do not define a permanent class or exclusive ability set.
- The player can dismantle and rebuild its engine during craft phases, subject to the rare-resource recycling rule.
- The pet's underlying shape and innate stats remain part of its identity.

Pets have their own innate combat stats, while tiles can add to or modify those stats. This allows two pets with similar construction capacity to have different combat potential.

## 7. Trinkets and Other Equipment

Trinkets provide special passive effects. They are stored separately from resources and do not use well bucket capacity.

Events are the source of found trinkets. The starting Top Hat is a test item supplied by the Craft prototype.

Possible trinket effects include:
- +10 HP.
- Heal 1 HP each turn.
- Trigger every outcome twice.
- Other pet-specific buffs or engine-modifying effects.

These examples illustrate the range of possible effects; they are not an exhaustive or final item list.

Items, events and other effects may also increase a pet's available grid capacity. Trinkets may contribute to team capacity or other character/team mechanics where specified.

## 8. Team Formation

### Team size

- The player starts with space for up to **three pets**.
- Additional formation capacity may be gained through trinkets, character classes or other effects.
- There is currently no specified universal maximum once capacity increases are considered.

### Formation and positioning

Formation is inspired by **Super Auto Pets**.

- Pets occupy slots in the player's formation. In Craft, moving a pet to an empty slot or returning it to reserve can leave a gap. Reordering across occupied slots preserves existing gaps.
- In Craft, each row runs from right to left, with the frontmost slot on the right of the first row to match Battle.
- Position affects which pet is targeted by enemies.
- Front-positioned pets are normally attacked first.
- Some enemy effects can bypass the front line.
- When the front unit on either side falls, the surviving formation slides forward until its next unit occupies the old front position. Craft slots and unit identities carry through the fight.
- Position can also affect which pets buff or otherwise interact with one another.

All characters can rearrange pet positions.

## 9. Characters

The character is the owner of the pets.

- All characters can swap or rearrange pet positions.
- Characters may provide bonuses that affect a pet or the team.
- Character selection determines which special actions are available before battle.
- Players may also hold special one-time items or use special actions before an auto-battle begins.

The exact character roster, character progression and complete rules for pre-battle actions remain under design.

### Wardrobe prototype

- Choose between Keeper, Tinker, and Scout in a 3D wardrobe. Cycling characters slides their outfits across the wardrobe.
- Hover a door to focus the camera on it. The left door shows the character name and a powers placeholder. The right door previews the shared starter pet board with its installed resources.
- All three characters use the same starter loadout in the prototype. Character-specific powers and loadouts remain under design.

## 10. Combat

Combat is an automated, turn-based system inspired by **Super Auto Pets**.

### Turn structure

Formation changes, special actions, and any one-time item use happen before combat begins. Once combat starts, rounds resolve automatically. During Battle, the player can change play speed and inspect enemy builds. See the [Battle inputs and outputs inventory](battle_inputs_outputs.md) for the pre-battle handoff and remaining design decisions.

Battle opens at **Stopped**, with both sides available to inspect. Press **Fight** in the header to begin combat at Normal speed and reveal the round number there.

Each combat round currently follows this order:

1. **Player phase.** In formation order, queue First Light for one surviving player pet at a time. Finish its chain, including impacts and reactions from either side, before queuing the next pet's First Light.
2. **Enemy phase.** Follow the same turn order for surviving enemies.
3. Once both sides finish their scheduled turns and the battle queue is empty, the next round begins.

Reactions enter the current chain and leave the reacting unit's scheduled First Light turn available.

Tile energy resets to 100 at the beginning of each new turn. Energy does not reset between individual pet actions or between actions within the same player or enemy phase.

### Play speed and visible chains

- Space individual triggered outcomes with a playback interval. The player can change speed during Battle, including mid-chain. **Stopped** holds advancement. **Slow**, **Normal**, and **Fast** use progressively shorter intervals. **Fastest** has zero interval. The resolution order stays the same at every setting.
- Switching into **Fast** starts it at its base rate. Every 25 trigger or outcome pops in that stretch of Fast multiply the playback rate by 1.10. The shorter interval also speeds up gold-cube flights. Cube landings and phase changes do not count as pops.
- Show a vertical list of pending resource icons above each pet or enemy with a chain. Add newer icons at the top. Resolve the oldest icon at the bottom, directly above the unit, and move the remaining icons down one slot after each pop. New activations can extend the list while it is draining, and very long lists can grow above the top of the screen.
- Show the resource that triggered a tile as a queued icon. When it pops, replace it with the tile's eligible outcomes in socket order. Direct activations such as Relay Right reveal the destination tile's outcomes directly. Each pop emits a short burst in the resource's colour.
- Stat effects launch a gold cube from the pop to the affected unit. The flight takes one playback interval at any distance. Stats update, the recipient flashes gold, and resulting triggers join the queue on impact. Stopped holds a flight in place. Fastest applies impacts without a travel delay.
- When an outcome has no effect, show a red border on its popping icon and give the reason in the action readout. An outcome that has no primary impact still contributes its Frenzy hit.
- Show the current round number during Battle. Resource sockets display the energy remaining on their tile as a backdrop that drains downward. At zero energy, show occupied sockets at 25% opacity. Briefly outline the actual socket when its trigger or outcome pops.
- On impact, show the signed change above the affected HP or shield value. Damage and shield loss appear red. Healing and shield gains appear green. The number rises and fades.

### Pet actions and targeting

- Attacks come from tile outcomes and Frenzy. Both sides' attack stats supply damage to outcomes such as Strike.
- Strike defaults to the opposing frontmost surviving unit.
- A pet's tile effects or other special rules can specify a different target or action.
- Tiles can add stats, cause effects, and apply buffs or debuffs.
- Pet innate stats and tile effects both contribute to combat performance.

### Defence and shield

The defence value represents a spendable shield pool. One point of shield is spent for each point of incoming damage it blocks. Any remaining damage reduces HP. For example, 3 shield blocks 3 points of an 8-damage hit, leaving 5 HP damage and 0 shield. A 1-damage hit against 3 shield uses 1 shield and leaves 2.

Recoil listens for a hit that the unit survives, including hits fully absorbed by shield.

### Bloodlust and the resource round limit

Bloodlust starts at the beginning of round 15. From that point on, the round-limit flag disables healing and shield generation from flagged resources. Rounds 1–14 are eligible. The flag applies to the individual resource, so eligible outcomes on the same tile can still resolve.

The cutoff is independent of tile energy and the per-round activation safeguard. At the cutoff, existing HP and shield carry forward under their ordinary rules. The final list of flagged resources remains open.

### Frenzy

Frenzy starts at the beginning of round 10 and stays active through the end of the battle. Each resolved outcome pop adds 1 attack damage against the opposing side's frontmost surviving unit. A player pet's pops damage the enemy frontline, and an enemy's pops damage the player frontline. This gives longer chains more opportunities to deal damage, including chains that mainly apply status effects. Change the arena background colour when Frenzy starts.

Frenzy and healing or shield generation can overlap during rounds 10–14. From round 15, Frenzy remains active alongside Bloodlust. The position of the extra attack damage within each outcome and how to handle rounds with no pops remain open.

### Enemy actions and targeting

- Enemies normally target the frontmost player pet.
- Some enemies can bypass the frontline through special effects.
- Enemy targeting and behaviour are determined by their stats and effect lists.

### Enemy information before and during Battle

- Hover an enemy in Battle Select to preview its health, attack, defence, and individual loot. Hover **Triggers and Actions** to see separate lists of its equipped triggers and outcomes. List each resource once.
- In Battle Select, keep the board layout, resource copy counts, and trigger-to-outcome pairings hidden.
- Once the Battle scene opens, click a pet or enemy to inspect its full tile layout and exact socket contents, including repeated resources and trigger-to-outcome pairings. Hover an occupied socket to see the resource effect and its tile's current energy out of 100.

### Battle outcomes and pet recovery

- If all enemies are defeated, the player wins.
- If all player pets are defeated, the player loses.
- On victory, fallen pets revive and both active and reserve pets recover to full health.
- Starting a new area also restores active and reserve pets to full health.

Pets therefore can be defeated during an encounter without necessarily being permanently lost from the run.

### Tile manipulation during combat

Tiles are not normally individually damaged or destroyed when their pet takes damage. Special battle effects may nevertheless manipulate them.

Potential effects include:
- Stun or temporarily disable a tile.
- Suppress or otherwise modify a tile's function.
- Redirect or temporarily steal a tile.
- Enhance a tile for a duration.
- Sacrifice a tile to produce a powerful effect.
- Clone a tile, potentially temporarily or permanently.

These are possible special mechanics rather than a confirmed complete feature list. They should remain relatively exceptional so that the player's constructed engine remains dependable.

## 11. Area Structure and Run Progression

### Area loop

An area consists of one complete progression loop:

**Craft → Route Selection → Battle → Loot → Route Selection → Event → Well / Bucket → Craft (next area)**

- **Craft:** Use retained resources to fill and rearrange the contents of the pet's tiles and recycle resources.
- **Battle:** Fight an enemy team.
- **Loot:** Review the resources awarded on victory, including the revealed bonus for each enemy.
- **Event:** Resolve an event, discover a pet or handle another special interaction.
- **Well / Bucket:** Choose which collected resources to retain for the next area, within the bucket's capacity.
- The next area begins with another craft phase.

The event and battle locations may sometimes have special variations. For example, an event may contain a special battle, resulting in two battles during that area. The intended ordering is that battle rewards are collected before the event is resolved.

### Choosing locations

- At each location choice, the player is presented with **three options**.
- All three options are the same type of location.
- For example, when choosing an event, the player chooses between three different events; when choosing a battle, the player chooses between three different battles.
- The player does not choose between unrelated location types at the same choice point.
- Rare or special choices may occasionally appear.

This creates route choice while preserving the intended sequence of location types.

### Event selection and encounters

After Loot, the player chooses from three event names. Hovering over a name shows that event's background and 3D effect. The other two offer buttons fade out during the preview. The name and hover preview give players clues they can learn across runs. Selecting an offer opens that event.

See the [event catalogue](event_catalogue.md) for encounter mechanics, hover previews, and open rules.

### Battle selection

- Generate three battle offers independently for each area. The current prototype generates lineups of one to five enemies, with randomized stats and one to four tiles per enemy. Grow a connected board by adding each tile in an empty orthogonal space beside the existing footprint. Relay Right can roll where a tile exists immediately to the right. If no tile rolls a turn-start trigger, there is a 90% chance to add one by replacing a trigger on a randomly chosen enemy tile.
- Select a route to inspect it. **Back to Craft** leaves the build editable and preserves the same offers for the area. **Enter Battle** commits the selected encounter and locks in the build.
- Show the lineup and scouting information on the left and the three routes on the right. Use the animated grey Craft frame around the preview, with a point connecting it to the selected route. Prototype enemies use 10–50 triangle placeholders each.

### Battle rewards

Battle rewards consist of resources. Each enemy rolls its own previewed drops and hidden bonus. The preview displays each accepted drop as a separate square icon. Hovering an icon shows the resource’s name and effect.

For previewed drops, use the following number of roll attempts for **each enemy**.

| Enemies in the encounter | Roll attempts per enemy |
| --- | --- |
| 1 | 3–5 |
| 2 | 2–5 |
| 3 | 1–5 |
| 4 | 0–5 |
| 5 | 0–4 |

Each attempt picks uniformly from the distinct trigger and outcome resources installed on that enemy’s tiles. The first copy of a resource is accepted automatically. If that enemy has already accepted a copy, the next copy has a 50% acceptance chance, the third has a 25% chance, the fourth has a 12.5% chance, and so on. A rejected duplicate consumes the attempt, so the final number of drops can fall below the minimum number of attempts.

The hidden bonus rolls independently for each enemy from the full resource catalogue. Counts of **0, 1, 2, 3, 4, and 5** have respective probabilities of **32%, 27%, 20%, 12%, 6%, and 3%**, averaging **1.42 resources per enemy**. The bonus stays hidden during scouting. Victory automatically adds both reward groups to the inventory, and the Loot screen shows them by enemy. Defeat awards no battle loot.

### Scene model and scene goals

A scene represents a meaningful change in the player's available actions or immediate objective. A variation of a scene, a different piece of content, or a UI window displayed over an existing scene does not require a new scene.

The planned scenes are:

- **Main menu / title:** Start a run, open Unlocks, access settings and quit.
- **Character select:** Choose the character and other pre-game run options before the first craft phase.
- **Craft:** Build, rearrange and recycle the contents of pet tiles. Manage resources, trinkets and pets and arrange the team within Craft.
- **Route selection:** Choose one of three battles after Craft, or one of three events after Loot. The planned reusable route-choice UI presents battles and events at their respective steps. Battle Select currently supports scouting and returning to Craft.
- **Battle:** Resolve normal battles, bosses, special encounters and fights against past pets. These are content variations of the same Battle scene.
- **Loot:** Present the battle result and collect rewards. A separate battle-results scene is not required.
- **Event:** Resolve events, including pet discovery and other special interactions. Pet discovery does not require a separate scene.
- **Well / Bucket:** Select which resources to retain for the next craft phase.
- **Pause:** Temporarily interrupt gameplay and provide resume, settings and quit actions. Available any time.
- **Game over:** Present the end of a failed run and the available next actions.
- **Victory:** Present completion of the planned 20-area run, including normal or secret endings and the option to continue into Endless Mode if available.
- **Unlocks:** Review discovered characters, pets, trinkets and achievements. This is accessible from the main menu.

The current gameplay progression is therefore:

The route-choice steps are specifically **Choose Battle (1 of 3)** and later **Choose Event (1 of 3)**; the player never chooses between a battle and an event at the same time.

**Character Select → Craft → Route Selection → Battle → Loot → Route Selection → Event → Well / Bucket → Craft**

No separate scenes are planned for pet formation, battle results, pet discovery, special encounters, individual boss types or other battle variations. These are handled within their parent scenes.

### Current progression prototype

Battle resolves the active formations automatically and sends the player to Loot on victory or Game Over on defeat. Strike uses the unit's attack, Guard grants 1 shield, and Mend restores 1 HP. During Frenzy, the bonus hit resolves after the outcome, using the frontmost opponent at that moment. In Bloodlust, Guard and Mend are skipped without a pop or energy cost. A Bloodlust round with no damage or shield spent currently ends the battle as a stalemate and sends the player to Game Over.

Choose Event temporarily offers The Toymaker, Quarry, and The Pawnshop for testing their hover previews. The weighted draw of three distinct names can be restored by disabling the preview override. Hovering fades the other two offers. The Event scene shows the selected encounter's name and continues to Well. Confirming the Well advances the area, resets the offers, and returns to Craft. Encounter rules and rewards, the remaining hover previews, and bucket retention remain planned.

### Rough scene navigation

The following is the initial button and transition layout. Buttons that stay within their current scene, such as event choices and craft actions, are not shown as scene transitions.

```text
Main Menu
  ├─ New Game ───────────────> Character Select
  ├─ Unlocks ────────────────> Unlocks
  ├─ Settings ───────────────> Settings window / menu overlay
  └─ Quit ───────────────────> Exit game

Unlocks
  └─ Back ───────────────────> Main Menu

Character Select
  ├─ Confirm / Start ────────> Craft
  └─ Back ───────────────────> Main Menu

Craft
  ├─ Continue / Choose Route > Route Selection
  ├─ Abandon Run ────────────> Main Menu (with confirmation)
  └─ P ──────────────────────> Pause, when enabled

Route Selection 1
  ├─ Select a route ─────────> Preview that encounter
  ├─ Enter Battle ───────────> Battle
  └─ Back to Craft ──────────> Craft

Battle
  ├─ Battle won ─────────────> Loot
  ├─ All pets defeated ──────> Game Over
  └─ P ──────────────────────> Pause, when enabled

Loot
  ├─ Continue ───────────────> Route Selection
  └─ P ──────────────────────> Pause, when enabled
  
Route Selection 2
  ├─ Event route ────────────> Event
  └─ Back ───────────────────> Previous scene

Event
  ├─ Complete event ─────────> Well / Bucket
  └─ P ──────────────────────> Pause, when enabled

Well / Bucket
  ├─ Confirm resources ──────> Craft
  └─ P ──────────────────────> Pause, when enabled

Game Over
  ├─ Restart ────────────────> Character Select
  └─ Main Menu ──────────────> Main Menu

Victory
  ├─ Continue Endless ───────> Craft (next area)
  └─ Main Menu ──────────────> Main Menu
```

### Pause behaviour

Pause is a reusable interruption state rather than a location in the run loop. Pressing **P** toggles Pause from any scene where pausing is enabled. The active scene is preserved underneath, and selecting Resume or pressing **P** again returns to that same scene without changing game state.

While paused, the pause presentation may display the existing 3D cube scene as its background or visual environment. Pausing can be disabled for screens or moments where interruption is not appropriate, such as transitions, the Main Menu, Game Over and Victory.

### Difficulty and bosses

- Enemies become stronger as the run progresses. Enemies get roughly 26% stronger per area (1.26^20 = 100-ish)
- A boss may appear approximately every third area (roughly every third regular battle).
- The exact boss cadence is not final.

### Run endpoint and endless mode

- An endpoint around **Area 20** is being considered.
- Endless mode may become available after the normal endpoint.
- Secret endings are possible.
- The exact ending structure and area count are not final.

### Unlocks and meta-progression

- New characters and other content may unlock during runs by performing special actions or meeting particular conditions.
- The design intention is to avoid meta currency and grind-based permanent progression.
- Unlocks should reward accomplishing something interesting, rather than simply repeating runs to accumulate currency.

## 12. Established Design Principles

1. **Pets are both combatants and engine platforms.** Their innate stats provide combat identity, while their grid layout determines construction possibilities.
2. **Tiles are programmable units.** Their triggers and outcomes determine their behaviour.
3. **Placement creates strategy.** The arrangement of tiles determines which spatial activation chains are possible.
4. **The grid stays readable.** Use a square grid while allowing diagonal relationships.
5. **The grid follows the pet's footprint.** Each tile can hold up to four resources, with empty sockets allowed.
6. **Pets are the combatants.** HP and defence belong to the pet as a whole, not to each individual tile.
7. **Engine disruption is deliberate, not routine.** Tile stun, sacrifice, cloning and similar effects are special mechanics rather than the standard result of taking damage.
8. **Found pets can have character without exclusive content.** Starting tiles or trinkets can create a distinctive discovery, while remaining reusable elsewhere.
9. **Resource capacity creates meaningful choices.** Players collect resources first, then decide what is worth retaining in the limited well bucket.
10. **The player builds before the battle, then watches the engine operate.** Construction and pre-battle preparation provide agency within automated combat.
11. **Run unlocks should reward achievements, not grinding.** Avoid a meta-currency loop that encourages repetition for its own sake.

## 13. Open Design Questions

These questions remain unresolved or only partially specified.

### Pet and grid details

- What are the exact grid dimensions and shapes of individual pets?
- Are pet grid shapes always contiguous, or can they contain separated sections?
- What are the exact base-stat ranges and how do pet rarity and species relate to innate HP, attack and defence?
- Can grid capacity be increased without limit in practice, or should individual effects have constraints?

### Tiles and resources

- What are the full catalogue of trigger and outcome resources and their individual rules?
- What exact counting convention is used for the pet-wide safeguard of 10 times total tile energy?
- Can resources be upgraded or transformed?
- What precisely qualifies as a common-only tile versus a tile containing rare resources for recycling purposes?
- How are event rewards, including trinkets, presented and collected?

### Combat

- How is raw damage calculated, can any effects bypass shield, and how does healing work?
- Which resources have the round-limit flag, and how should the cutoff be communicated during Battle?
- Should effects be able to change the order in which pets queue their phase-start triggers?
- How are buffs, debuffs, stun durations and other status effects timed?

### Characters, items and progression

- Where do pre-battle actions and one-time items appear in the flow, and what are their limits, costs, and targeting rules?
- What are the full rules for trinket slots, stacking and duplicate effects?
- What is the final area and boss cadence?
- What are the conditions for secret endings and character unlocks?
- What happens to the run after the normal endpoint, and how does endless mode scale?

## 14. Current Working Model

The player selects a character who owns a team of pets. Each pet has innate combat stats and a distinctive grid layout, with capacity generally averaging around five cells for Common pets and ten for Rare pets. The player constructs each pet's engine by arranging resources across its tiles. Each tile has up to four interchangeable sockets containing trigger and/or outcome resources. An event queues one activation per matching trigger socket. All outcomes execute in socket order. Outcomes define their own targets and can directly activate other tiles through spatial relationships, including diagonals. Direct activations are processed through a FIFO queue, and can bypass the target tile's own triggers. Tiles have a 100-energy baseline per turn; outcomes cost energy, energy can be transferred between tiles, and temporary overflow or negative energy is allowed. A pet-wide safeguard limits runaway activation chains. Trinkets provide passive effects and may modify pets or their engines.

The run proceeds through repeated areas. Each area contains a craft phase, an event, a battle, loot collection and a well interaction. At the well, the player chooses which resources to retain in a limited-capacity bucket for the next craft phase. At each location choice, the player selects one of three options of the same location type.

Before battle, the player can scout three stable offers by comparing enemy stats, triggers, outcomes, and previewed drops. The player can return to Craft to adjust the team before committing. Combat resolves automatically in alternating player and enemy phases. During Battle, players can inspect full enemy builds and change how quickly individual outcomes resolve. Position affects targeting and pet interactions, and character-specific actions and one-time items remain under design. Victory awards the previewed drops and hidden bonuses and restores pets to full health. Losing occurs when all player pets are defeated.

The run grows harder over time, may feature bosses every few areas, and may end around Area 20 before offering endless mode. Secret endings and achievement-based unlocks are possible. The design avoids grind-based meta currency.

This model captures the current direction while keeping unresolved numerical rules, content details and edge cases open for future design.

## Key new ideas to think about (random)
- Changing the environment but not changing what the player does in the environment is what causes bad replayability
- Be intentionally weird
- Some rare fights can be against your past pets
