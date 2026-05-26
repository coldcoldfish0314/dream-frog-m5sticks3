# Dream Frog for M5StickS3

A tiny dreamy frog game firmware for M5StickS3.

## Play

- The game starts with a short `DREAM FROG` intro animation.
- Tilt the StickS3 to turn and gently move the frog.
- Press the blue/front button to croak and shoot the frog tongue.
- Catch falling dream drops, star bugs, and moon jellies.
- Chain five catches for rainbow tongue mode.
- Combo streaks make the frog move faster.
- Every two missed drops drains one dream energy. Press the blue button to restart.

## Build

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run --environment m5stack-sticks3
```

## Upload

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run --environment m5stack-sticks3 --target upload
```
