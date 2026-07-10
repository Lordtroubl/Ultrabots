# Original Game Mechanics Research

## Identification

The correct reference is **Ultrabots**, developed by NovaLogic and published by Electronic Arts for MS-DOS in 1993. It was sold as **Xenobots** in Europe.

This identification is high confidence. The title, robot roster, direct-control structure, and unusual relay-grid mechanic all match independent historical descriptions and the surviving manual listing.

## What the original game was

Ultrabots was a single-player, real-time vehicle combat and tactical command hybrid. The player deployed several giant robots, could directly control one from a first-person cockpit, and could switch between active units through a tactical map. Robots not under direct control continued under issued orders.

It was not a factory-management game. A base existed as a strategic objective and repair location, but conveyors, assembly stations, car production, and production-line optimization were not the defining play pattern.

## Confirmed mechanics

### Manual-verified command structure

The 94-page original manual confirms that the strategic layer was a persistent Situation Room rather than a simple pause map. Its roster exposed every deployed unit, damage state, location, heading, speed, current automatic program, remote camera, communications, base inventory, and base power allocation.

The shared automatic programs were hold position, sentry, sentry with pursuit, return to base, go to position, shadow, shadow with pursuit, patrol, go to unit, and engage. The infrastructure unit also had dense, sparse, and probe relay-deployment programs. Programs used either a destination point or another unit as their subject.

### Manual-verified base economy

Base output was divided between three live consumers:

- The field net, whose demand increased with the number of relays and deployed robots.
- Repair, which controlled the rate at which returned robots and damaged relays were restored.
- Relay construction, which controlled replacement-relay production.

Unassigned output remained reserve capacity but did not accumulate. Minor field repair was possible inside a healthy powered net, while full restoration occurred more quickly at base.

### Multi-unit command and direct control

- The player controlled a group rather than a single permanent avatar.
- Control could move between active robots during a battle.
- Unoccupied robots operated autonomously from strategic orders.
- Contemporary product descriptions list orders such as engage, shadow, pursue, patrol, and retreat.
- A tactical map linked the command layer to first-person action.

### Specialized robot roles

The original roster had three complementary roles:

1. A heavily armed and armored primary combat unit.
2. A slow, vulnerable infrastructure unit that could place and dismantle power relays, with a powerful limited weapon.
3. A fast reconnaissance unit with lighter weapons, strong battery range, sensors, and mines.

The important mechanic is interdependence: reconnaissance finds a route, engineering extends power, and combat units protect the advance. The original names and designs are not required for that relationship.

### Battlefield power grid

- Power originated at a protected base and extended through microwave relay nodes.
- Robots inside coverage drew grid power.
- Robots leaving coverage switched to limited onboard batteries.
- Battery endurance constrained scouting, attacks, retreats, and rescue operations.
- Only the infrastructure specialist could extend or dismantle the relay network.
- Relay placement created a vulnerable logistical front line toward the enemy base.
- Losing grid access could strand damaged units and force a rescue by extending the network.
- Each relay could seek alternate nearby links, so redundant patterns survived individual failures better than a single penetration chain.
- A disconnected section shut down in sequence but could reactivate when a new source link appeared.
- Newly deployed relays began neutral and could be claimed by whichever network energized them first.

The original appears to have emphasized reach and continuity more than detailed electrical simulation. Ultrabots will retain the spatial strategy while deepening capacity, load, storage, efficiency, overload, and recovery.

### Combat, damage, and recovery

- Each robot role had distinct speed, protection, sensors, weapons, and tactical purpose.
- Damage degraded robot control and subsystems rather than acting only as a single health number.
- Units had limited field recovery and could return to their base for fuller repairs after a delay.
- Weapons and countermeasures included conventional direct fire, mines, a heavy guided weapon, cloaking, and electronic decoys.
- Battles culminated in reaching and destroying the opposing base.
- Monitored subsystems included helm, sensors, individual weapons, communications, targeting, life support, defensive equipment, and the infrastructure unit's cargo bay.
- The reconnaissance unit could change its standing profile to hide behind terrain but had to return to normal height before moving.
- The infrastructure unit physically carried, deployed, recovered, dumped, and repaired relay cargo.

### Visual and interface guidance

The manual's annotated screens establish a consistent visual grammar: a large central forward or map display, compact monochrome readouts, a persistent navigation/helm area, role-specific weapon and utility panels, and strong mechanical framing around the useful view. The modern project uses this hierarchy and density as guidance while creating new geometry, colors, typography, labels, and panel arrangements.

### Mission structure

The core battle rhythm was:

1. Scout terrain and enemy positions.
2. Choose a route from the tactical map.
3. Extend a relay corridor with the engineering unit.
4. Protect the engineer and relay chain with combat units.
5. Switch direct control to whichever unit needs intervention.
6. Disrupt enemy units or infrastructure.
7. Recover damaged or stranded robots.
8. Reach and defeat the opposing base or mission objective.

## Confidence boundaries

The direct-control switching, three-role roster, tactical orders, relay power, batteries, base repair, subsystem degradation, and base-destruction objective are consistently supported. Exact numeric balance, full order lists, detailed AI rules, and mission-by-mission scripting require further manual or executable study before being treated as authoritative.

## Research sources

- [Ultrabots overview and historical gameplay summary](https://en.wikipedia.org/wiki/Ultrabots)
- [MobyGames entry and contemporary game description](https://www.mobygames.com/game/1399/ultrabots/)
- [Electronic Arts product-description details](https://gamefaqs.gamespot.com/pc/926304-ultrabots/data)
- [Surviving Ultrabots/Xenobots manual listing](https://www.oldgames.sk/en/game/ultrabots/download/3627/)
- [Original PC manual scan](https://files.replacementdocs.com/Ultrabots_-_Manual_-_PC.pdf)
- [Computer Gaming World issue 108 contemporary review](https://www.cgwmuseum.org/galleries/issues/cgw_108.pdf)

These sources are used to identify functional ideas and historical facts, not to reproduce protected text, art, characters, maps, or code.
