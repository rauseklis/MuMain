# Farm spots on the TAB map

The TAB map shows a red dot on each monster farm spot. Hovering over a dot shows the monsters and how many, for example
`Elite Yeti x5, Yeti x2`. Kalima has no TAB map, so its spots are not shown.

The client keeps its own list of spots (`src/source/UI/NewUI/HUD/FarmSpots.cpp`). When spots are added or moved on the server,
update that list and ship a new client.
