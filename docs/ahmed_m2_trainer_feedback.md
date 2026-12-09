# M2 trainer animation and hit feedback

- Existing 32×32 directional sprite sheets, grid timing, health and 750-ms hit protection are preserved.
- A real movement step begins in a walk pose. When a puzzle teleports a trainer, the animation resets to idle; the original spawn is unchanged.
- Damage flashes a red outline while keeping the sprite fully opaque. Each Explorer holds its own state. The existing 750-ms protection and health bounds remain unchanged. Reset clears the outline.
- The fallback drawing path also displays hit feedback. Collision geometry stays unchanged.

Manual test: verify both trainers independently walk in four directions, stop, face a blocked wall, and return to idle after puzzle teleport; take damage on a hazard, check red outline, opacity, protection and HP; wait 750 ms then hit again; die and restart. Verify sprite art and camera.

Run `tests/trainer_feedback_m2.pro` in Qt Creator for the new behavioral test. Build and playtest required before merge.
