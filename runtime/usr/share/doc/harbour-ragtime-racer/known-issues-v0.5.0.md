# Ragtime Racer v0.5.0 — Known Issues

## Intermittent white terrain on Symphony Bowl

Terrain may intermittently appear white during high-speed
descents or when travelling away from the intended race route
on Symphony Bowl.

The issue has also occurred following a fresh game launch.
No equivalent issue was reported on the other tested courses.

Nighttime textures loaded successfully. No explicit calls to
the legacy fog-disable getter were found.

Root cause: not established.
Renderer modifications: none.
Disposition: deferred for a future graphics optimization update.
