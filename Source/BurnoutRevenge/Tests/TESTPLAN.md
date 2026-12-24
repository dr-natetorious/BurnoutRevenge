# Burnout Revenge — Manual Test Plan

Run this checklist after every significant change. Failures at lower tiers block all higher work.

Automated tests (Tiers 1 & 3 unit): Session Frontend → Automation → `BurnoutRevenge.*`

---

## Tier 1 — Engine & Spawn

Run automated: `BurnoutRevenge.Game.Tier1.*`

| # | Test | Pass | Notes |
|---|------|------|-------|
| 1.1 | Editor opens without crash | ☐ | |
| 1.2 | Press Play — no crash within 5 seconds | ☐ | |
| 1.3 | Car is visible in viewport | ☐ | |
| 1.4 | Car is not embedded in a building or road | ☐ | |
| 1.5 | Car is not floating above the ground | ☐ | |

---

## Tier 2 — Basic Movement

Manual only — requires feel assessment.

| # | Test | Pass | Notes |
|---|------|------|-------|
| 2.1 | Press W (or Up) — car moves forward | ☐ | |
| 2.2 | Press S (or Down) — car slows / reverses | ☐ | |
| 2.3 | Press A / D — car steers left / right | ☐ | |
| 2.4 | Release all inputs — car decelerates naturally | ☐ | |
| 2.5 | Car does not fall through the ground while driving | ☐ | |
| 2.6 | Car reaches at least 60 km/h on open road | ☐ | |

---

## Tier 3 — City Generation

Run automated: `BurnoutRevenge.Geometry.*` and `BurnoutRevenge.Game.Tier3.*`

| # | Test | Pass | Notes |
|---|------|------|-------|
| 3.1 | `GridChunkHasRoads` passes | ☐ | |
| 3.2 | `RadialChunkHasRoads` passes | ☐ | |
| 3.3 | `ChunkOutsideRadiusIsEmpty` passes | ☐ | |
| 3.4 | `BuildingHeightsInRange` passes | ☐ | |
| 3.5 | `SpawnPositionHasNoBuilding` passes | ☐ | |
| 3.6 | `DHashIsDeterministic` passes | ☐ | |
| 3.7 | Loading progress bar visible and advances to 100% | ☐ | |
| 3.8 | Road geometry visible around spawn | ☐ | |
| 3.9 | Buildings visible but not blocking the road | ☐ | |

---

## Tier 4 — Streaming & City Switching

Manual only.

| # | Test | Pass | Notes |
|---|------|------|-------|
| 4.1 | Drive 500m north — new chunks appear ahead | ☐ | |
| 4.2 | Drive 500m north — chunks behind unload (check log) | ☐ | |
| 4.3 | Press Tab — city select overlay appears | ☐ | |
| 4.4 | Select Hong Kong — new geometry loads, old clears | ☐ | |
| 4.5 | Switch city 3 times — no crash or stall | ☐ | |
| 4.6 | Hong Kong looks visually different from NYC | ☐ | different palette / block size |
| 4.7 | Paris (radial) has spoke roads from center | ☐ | |

---

## Tier 5 — Game Feel & Systems

Manual only.

| # | Test | Pass | Notes |
|---|------|------|-------|
| 5.1 | Hold Space (boost) — speed increases noticeably | ☐ | |
| 5.2 | Boost bar depletes while boosting | ☐ | |
| 5.3 | Boost bar recharges when not boosting | ☐ | |
| 5.4 | Speed readout on HUD matches perceived speed | ☐ | |
| 5.5 | Drive close to a traffic vehicle — NEAR MISS flash | ☐ | |
| 5.6 | Ram traffic vehicle at speed — TAKEDOWN flash | ☐ | |
| 5.7 | Score increments on takedown | ☐ | |

---

## Tier 6 — Full Loop

Manual only. Run after all above pass.

| # | Test | Pass | Notes |
|---|------|------|-------|
| 6.1 | All 20 cities load without crash | ☐ | Tab through each |
| 6.2 | Drive continuously for 60 seconds — no freeze | ☐ | |
| 6.3 | Game over screen appears (Road Rage mode timer) | ☐ | |
| 6.4 | Final score displayed correctly | ☐ | |

---

## Failure Protocol

- Tier 1 fail → fix before any other work
- Tier 2 fail → fix physics/input before touching city gen
- Tier 3 fail → fix generation before streaming/switching
- Never skip tiers — a Tier 5 bug that's actually a Tier 1 bug wastes hours
