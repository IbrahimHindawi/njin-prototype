# Paradox Synthesis
A fast paced 3D roguelike game where players can experiment with different builds & enjoy powerful mechanics!

## Core:
engine building
surviving
randomness

## Roguelike:
### Roguelikes are about Engine Building:
- You build something up and control it.
- You can try something new on each run and see how it fares.
- Roguelikes are Compressed RPGs that are different of each run.
- It is critical to think of the builds (items, spells etc...)
- Permadeath!

### tips:
think about extremes:
- make two distince classes (wizard & thief)
- test engine building in some non-proc dungeon
- prototype to test the unknowns!

### control & aggro build
Control & Aggro are two extremes of playstyle usually in card games (or Engine Building):
- Control is something tanky/defense until they can nuke everyone
- Aggro is something offense as fast as possible

### avoid
- Procedural levels are not core to Roguelikes but it helps with replayability.

## Roadmap:
You wanna frontload your development so that things can become easier down the line.
- Main Menu
- Settings Menu
- Pause Menu

## TODO
- [ ] assets
    - [ ] serialization
- [ ] level Progression
    - [ ] level loading/unloading
    - [ ] JSON load levels
    - [ ] JSON load entity stats
- [ ] art
    - [ ] characters
    - [ ] environments
- [ ] tools
    - [ ] asset cooker
    - [ ] level designer
- [ ] gameplay
    - [x] implement dodge root motion xform       
    - [ ] rework time representation to i32 vs f32
    - [ ] parametrize time instead of having the state machine control it implicitly
    - [ ] implement attack combos
    - [ ] rework cooldown data structure          
    - [ ] lock rotation
    - [ ] fix last hit anim bug
    - [ ] slower enemy attacks
    - [ ] shield bash stun
    - [ ] combat
        - [x] area attacks
        - [x] action system for attacks & spells
    - [ ] stats
    - [ ] items/gear/powerups
- [ ] implement ashen knight
    - [ ] trait smoldering core   
        - [ ] generate ember every few seconds (needs ui)
    - [ ] attack greatsword sweep 
        - [ ] attack greatsword sweep combo
    - [ ] power ash breaker       
        - [ ] smash ground creating shockwave & burning debuff
    - [ ] special infernal lunge  
        - [ ] leap forward and slash leaving trail of fire
    - [ ] defense cinder guard    
        - [ ] invincibility frames
    - [ ] ultimate cataclysm brand
        - [ ] aoe burn
- [ ] audio
    - [ ] implement OpenAL
- [ ] ui
    - [ ] ui project from camera
    - [ ] ui layout engine
    - [ ] ui instanced quad drawing
    - [ ] ui follow camera
    - [ ] menus
    - [ ] hud
- [ ] ai
    - [ ] add ai aggro
    - [ ] path finding
- [ ] vfx
    - [ ] sprite with animated texture
    - [ ] polygonal sweep
    - [ ] particle system
- [x] charcter
    - [x] Idle
    - [x] Run
    - [x] ActionMain : Randomize(Sword Swipe/Sword Stab/Kick)
    - [x] ActionSpecial : Impale
    - [x] ActionDefense : Shield Bash
    - [x] ActionDash : Dash
    - [x] ActionPower : Slow Sword Overhead Slash
    - [x] ActionTrait : Shout for Berzerk
    - [x] ActionUltimate : Firestorm
    - [x] ActionInteract : Grab
- [ ] engine
    - [ ] timestep
      - [ ] casey
      - [ ] fix your timestep
      - [ ] fleury
    - [ ] input
      - [ ] review what casey did
      - [ ] remove axial lock on controller
    - [ ] optimization
      - [ ] CPU
        - [ ] culling
        - [ ] separate simulation steps from rendering steps
        - [ ] damage and collisions are O(n2)
          - [ ] spatial hash (gather process scatter)
          - [ ] brute force multithreading
      - [ ] GPU
        - [ ] culling
        - [ ] instancing
        - [ ] animation system
