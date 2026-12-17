# Event catalogue

After Loot, the player chooses from three event offers. Each offer shows only the event name. Hovering changes the background and plays a distinct 3D effect, giving players clues they can learn across runs. The other two offer buttons fade out while an offer is hovered so the player can see the preview. Selecting an offer opens the event.

Use the wardrobe's rough low-poly style for event backgrounds. Faceted shapes can stand in for circles and curves.

Each event should have a stable ID, a display name, hover presentation, offer rules, and resolution logic. The route screen can use the same hover and selection behavior for every event. Events can reuse interactions such as selecting a resource or pet, confirming a trade, and starting a battle. `GameState` should track any history, stored items, and pending effects that need to survive a scene transition or carry into a later area.

## Resources

1. **The Trader.** Offer three resources the player does not own when the event begins. Trade any two owned resources for one of the offered resources. The player can trade as many times as they can pay, and the three offers stay fixed throughout the visit.
   - **Hover preview.** A large brown wooden table in the style of the wardrobe, set in a dark hallway. Two resource icons drift above the table, moving along all three axes and rotating around all three axes. Use translucent rectangles to simulate the hallway fog.
2. **Scrap Heap.** Take one copy of a resource the player currently owns.
   - **Hover preview.** Resources jut out in piles from the walls. Every resource shown comes from the player's inventory. Occasionally, one breaks loose from a wall and falls into the background.
3. **Toll Troll.** Give the Troll one resource to pass. On a later visit, the Troll gives the player five free copies of that resource instead. If the player hands over no resource, fight the Troll and earn two common resources on victory.
   - **Hover preview.** A stone tunnel with a toll booth beside a lowered toll beam that blocks the passage.
4. **Storehouse.** Deposit any amount of resources from the battle. If the player deposits resources, the Storehouse keeps appearing among event offers until chosen. On that return visit, retrieve all deposited resources. The Storehouse then stops appearing for the rest of the run.
   - **Hover preview.** A large metal shutter door opens very slowly. It reveals an empty room on the first visit and random piles of resources on the second visit.
5. **The Stones.** Take one of three offered common resources for free.
   - **Hover preview.** Grassy fields under a blue sky, reminiscent of the old Windows wallpaper. Square stone platforms dot the field at varying distances from the viewer. Wispy, faceted clouds drift across the sky at different speeds.

## Pets

6. **Kennel (rare).** Take one new pet from a choice of three.
   - **Hover preview.** Six dog kennels sit at different angles and depths across a muddy landscape under a dark sky. Occasionally, a generated pet tile grid peeks out from one of the doorways.
7. **Burrow.** Add one tile to an existing pet of the player's choice.
   - **Hover preview.** A large dirt hole in grassy ground fills most of the background. The interior is dark and barely visible, and small grey particles float out of the opening.
8. **The Den.** Fight three enemies. On victory, choose one of those three enemies to keep as a pet.
   - **Hover preview.** A cave entrance opens in the side of a wall above muddy, grassy ground. Random pets come and go through the entrance.
9. **The Trail.** Choose one of six events. That event is guaranteed to appear among the next set of event offers.
   - **Hover preview.** A wooden signpost stands on the grass between the two branches of a dirt path, set back from the fork. An arrow-shaped sign points down each branch. The signpost sways in the wind.
10. **The Rest.** Choose a pet and give it +5 HP, +1 Damage, or +5 Shield.
    - **Hover preview.** A small campfire burns in the dark, with particles flickering around the flames and drifting away from them.

## Trinkets

11. **The Workshop (rare).** Take one of three offered trinkets for free.
    - **Hover preview.** A wooden table similar to The Trader's, with trinkets from the game's catalogue resting on the tabletop and scattered around it.
12. **The Cabinet.** Take a copy of a trinket the player already owns.
    - **Hover preview.** Five filing cabinets stand in the background. Their drawers open and close at random.
13. **The Toymaker.** Trade two resources for a random trinket. The player can make this trade up to twice per visit.
    - **Hover preview.** A wooden table like The Workshop's, with both trinkets and resources scattered on and around it.
14. **Quarry (rare).** Fight an encounter and earn a rare trinket on victory.
    - **Hover preview.** A vast open-pit quarry with switchback ramps cut into the terraced rock walls. Pets look tiny in the distance as they climb. When they round a corner in the ramp, they slowly fade away before reaching the higher levels.
15. **The Pawnshop.** Give up a trinket to take one of three offered rare resources.
    - **Hover preview.** A wooden table like The Trader's displays a set of trinkets on ornate pedestals.

## Enemies and battles

16. **Campsite.** Fight an encounter that awards normal battle resources on victory.
    - **Hover preview.** A small campfire burns in the dark with flickering particles, as in The Rest. Tents are pitched at scattered spots around the fire.
17. **Watch Tower.** Remove one enemy from the next battle.
    - **Hover preview.** From a low angle, the camera looks up toward the top of a wooden fire lookout tower. The moon moves slowly in an arc behind the tower.
18. **Arms Dealer.** Give up one resource from inventory. Each enemy in the next battle equips a copy and can use it against the player. Each enemy is also guaranteed to drop one copy of that resource.
    - **Hover preview.** Resources are strapped to a metal grate styled like a gun rack. Indistinct shapes move around behind the grate.
19. **War Banner.** Reduce enemy HP by 5 in the next battle.
    - **Hover preview.** A muddy, barren field lies under a dark sky. A lone banner in the distance ripples in the wind.
20. **The Musket.** Increase pet Damage by 1 in the next battle.
    - **Hover preview.** A musket rests on a wooden table like The Trader's. Particles occasionally float off the musket and sway as they drift around it.

## Crafting

21. **The Library.** Gain a one-use decraft token that lets the player remove a rare resource when crafting.
    - **Hover preview.** Bookshelves line the walls of a spacious library, with a table in the centre. Occasionally, a book floats around in the background.
22. **The Round Table.** Merge two resources into one combined resource that occupies a single socket.
    - **Hover preview.** A wooden table in The Trader's style, with a roughly round, faceted tabletop.
23. **The Anvil (rare).** Increase a resource's value by 1.
    - **Hover preview.** A large metal anvil sits on a wooden table like The Trader's.
24. **Spare (rare).** During Craft, gain one ghostly copy of every resource the player has. The copies can also be used during the next event, including as trade payment. Remove all remaining ghostly copies after that event.
    - **Hover preview.** A ghostly shape moves quickly around a wooden table like The Trader's, passing through objects and leaving floating particles in its wake. A small bowling pin is tucked away in a corner.
25. **The Kiln.** Give up two copies of the same resource to receive one rare resource.
    - **Hover preview.** Six blacksmith kilns line the walls of a stone hallway. They occasionally spew hot particles onto the floor.

## Run rules

26. **Clock Tower.** When the player reaches the Well, repeat the current area with new random battles and loot. Keep the loot already earned.
    - **Hover preview.** The camera looks up from a low angle, as in Watch Tower. A clock ticks at the top of the clock tower.
27. **Ritual.** Sacrifice a pet and lose the items on it in exchange for a rare trinket and a rare resource.
    - **Hover preview.** A stone monolith stands beside a circle on the ground marked with random inscriptions. Red particles float up from the ground.
28. **Big Bucket.** Increase Well bucket capacity by 2 for the rest of the run.
    - **Hover preview.** A large bucket sits on a wooden table like The Trader's.
29. **The House.** Increase the chance of bonus loot.
    - **Hover preview.** A small cottage sits on a distant hill beyond a field in daylight. Clouds drift past overhead.
30. **The Book.** Choose one stat to reduce by 3 HP, 1 Damage, or 3 Shield, and a different stat to increase by 4 HP, 2 Damage, or 4 Shield. Apply the same exchange to every pet the player owns.
    - **Hover preview.** A large book rests on a wooden table like The Trader's. The book flips between pages at random, with each page showing a different pet the player owns.

## Additional events

31. **Salon.** Choose two distinct pets and increase one chosen stat on each pet by 1.
    - **Hover preview.** Use the Kennel scene, with the dog kennels in different shades of pink.
32. **Mines (rare).** Trade 3 HP from one pet for a rare trinket.
    - **Hover preview.** A cave entrance like The Den's, with a minecart on a rail track and lanterns and pickaxes placed around the scene.
33. **Cemetery.** Dig up one extra loot drop per enemy in the previous battle.
    - **Hover preview.** At night, ghostly particles drift among the graves of a simple cemetery enclosed by an iron fence. A dead tree stands in the background.
34. **Shop** Trade 3 resources for 1 of 3 trinkets.
    - **Hover preview.** A wooden table like The Trader's, with a mix of resources, trinkets, and books scattered around it.
35. **Pet Shop** Trade 5 resources for 1 of 3 pets.
    - **Hover preview.** Use the Shop scene, with a random pet behind the counter as the shopkeeper. Frame the view as though the player is trading directly with the pet.

## Rules to settle before implementation

- **Ownership and payment.** Decide which actions can inspect or consume equipped resources and trinkets, and which need loose inventory. For the Trader, settle whether a resource already acquired during the visit can still be bought again from the fixed offer list.
- **Event battles and rewards.** Decide how the player returns to the event after a fight and whether the specified rewards for Toll Troll, The Den, and Quarry replace or supplement normal battle loot. Decide what Cemetery rolls for each enemy.
- **Guaranteed offers and battle changes.** Decide how to fit The Trail and a pending Storehouse into the same set of three offers. Define which encounter consumes a next-battle effect, and what Watch Tower does if the encounter has one enemy.
- **Crafting interactions.** Define how a merged resource activates and which resource values The Anvil can change. Track ghostly copies through sockets as well as loose inventory, and decide what happens when a copy is merged or converted before it expires.
- **Stat changes.** Define how HP and Shield changes apply to pet stats and combat starting values. Decide how costs and penalties work when a stat is too low, and whether Ritual can consume the player's last pet.
- **Area and loot rules.** Define when Clock Tower repeats the area relative to the Well's retention step, and which area state is rerolled. Set the amount and duration of The House's bonus and how it changes the bonus-loot rolls.
