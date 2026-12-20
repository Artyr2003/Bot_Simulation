SoA optimization: direct cell index for scan and attack

Changes:
- World.h adds CellState and fast, bounds-check-free accessors for coordinates already validated by the caller.
- BotSoA.h scan() and attack() read bot ID and biomass with one flattened-grid index calculation via cellStateFast().
- findFreeCell() and movement use the combined cell read; validated cell mutations use fast setters.
- transfer reads the adjacent bot ID through getBotIdFast().
- Existing safe public World methods remain available for UI/other code.

Safety contract:
The Fast methods require valid row/column coordinates. BotSoA checks the Y range and wraps X before calling them. Keep fast methods internal to code that establishes these preconditions; use checked public methods for arbitrary external coordinates.

Validation:
The standalone native SoA test compiled and ran with clang++ -std=c++17 -O2 in this environment. This is not a full GUI application build or a performance benchmark. No speedup percentage is claimed; compare repeated benchmark runs before/after with identical seed and workload.

Lifecycle optimization:
- At the start of a turn, SoA columns reserve capacity for up to one child per currently active bot, reducing repeated reallocations during reproduction.
- Dead bots are removed with tail-slot replacement, but all SoA columns are resized only once after the removal pass instead of calling pop_back() on every column for each dead bot.
- The standalone test passes with clang++ -std=c++17 -O1. No benchmark has been run, so no quantitative speedup is claimed.
