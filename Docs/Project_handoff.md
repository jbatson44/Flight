# Unreal Engine Flight & Skirmish Project — Context Brief

## 1. Architecture & Current State
- **Engine & Language:** Unreal Engine C++ (module macro `FLIGHT_API`, project includes `FlyingPlayerController`, `FlyingPlayerShip`, `FlyingShip`, `WeaponBase`, `ShipProjectile`, `PlayerHUDWidget`, `HealthComponent`, target/health interfaces).
- **Source Control:** Migrated from Diversion to a GitHub repository (regenerate `.sln` via `.uproject` after deleting `Binaries/`, `Intermediate/`, `Saved/`, `.vs/`).

## 2. Flight & Virtual Joystick Controls
- **Virtual Joystick (`AFlyingPlayerController`):**
  - `VirtualCursorOffset` accumulates mouse/stick input (`Yaw`, `Pitch`) and stays persistent until moved back toward center (`MouseDeadZone`).
  - Clamped to `MouseControlRadius`, normalized past `MouseDeadZone`, shaped with `StickResponseExponent`, and sent to `ControlledShip->SetYawInput` / `SetPitchInput`.
  - `bInvertPitch` controls vertical pitch sign; crosshair screen offset applies the matching vertical sign so the reticle aligns with pitch direction.
- **Ship Movement (`AFlyingPlayerShip` / `AFlyingShip`):**
  - Supports throttle, strafe, vertical thrust, yaw, pitch, and roll.
  - Uses continuous turn rate per tick rather than snapping to a static target angle.

## 3. Weapons, Targeting & HUD
- **Weapons (`AWeaponBase`):** Two weapon types—a single-shot cannon on click and a homing missile launcher that fires/tracks when a target is locked.
- **Aiming & Lead Indicator:**
  - Aim trace deprojects `CrosshairScreenPos` into world space so firing inside the deadzone aims toward the cursor/crosshair rather than strictly straight ahead.
  - Projectiles inherit ship velocity; `AFlyingShip::GetAimAssistPoint` solves a quadratic intercept (`RelativeVelocity` needs `TargetVelocity - ShooterVelocity` when accounting for shooter movement, and weapon shot direction compensates for inherited ship velocity).
  - Lead indicator (`AimTargetWidget`) is still being tuned/fixed for moving targets.
- **Targeting & HUD:** Target lock, target indicator widget, target name/health display, player health HUD, and ammo HUD (bound via `OnWeaponEquipped` / `OnAmmoChanged`) are implemented.

## 4. Roadmap
1. **Immediate:** Fix & verify moving-target lead indicator (`GetAimAssistPoint` + `UpdateAimIndicator` + velocity inheritance compensation).
2. **Combat Loop:** Add runtime switching between the 2 weapons, add moving practice AI ships (patrol/orbit/weave), and add battle win/loss states (victory screen or game over / return to menu).
3. **Skirmishes:** Add faction/team IDs (ally vs. enemy), fighter AI, and capital ship AI/turrets for *Star Wars*-style ally-vs-enemy battles.
4. **Campaign Layer:** Build a simplified *Mount & Blade*-style overworld/board where player/friendly/enemy fleets move toward Points of Interest (planets, space stations), trigger skirmishes on encounter, and conquer all POIs to win.