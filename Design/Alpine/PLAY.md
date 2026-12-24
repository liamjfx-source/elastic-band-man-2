# Ride from High Ridge to Gornergrat

## On Liam’s Windows PC

Open **Blackwater V2 - High Ridge Railway Connection (Test)** from the desktop. The first recorded cold start took about 92 seconds before the player appeared. Let the window load. Leave the other Unreal sessions closed during the trial.

1. At ski hire press **T** or the controller’s **B** button to transfer directly to Zermatt GGB. For the longer approach, follow the arrow out of the building and use the same button at the outside gate. The walk is steep. R or D-pad up reverses the walking guide.
2. At Zermatt walk near the open doors. Choose **Gornergrat** or an intermediate stop with the arrow keys, D-pad left or right, or the station tiles. Press **Q** to bring the next suitable train to the platform. Boarding with **E** costs £2 from a £12 test purse.
3. Ride normally, look out of both windows and try the aisle, passenger and tracking cameras. Change views with **C**, look with right drag or the right stick, zoom with the wheel or triggers and reset with **F**. **H** hides the panel. Press **K** to skip the ride if desired.
4. **E** before departure cancels and refunds the fare. After departure it lets you off at an intermediate open platform. At your destination the game looks for a safe place to put you back on foot. Keep clear of the doorways and rails. **Home** on foot returns you to the last safe platform in this trial.
5. Select **Zermatt GGB**, then **Q** and **E** to travel back. At Zermatt, press **T** or **B** near the doors to return to the same High Ridge entrance. From the outer gate, follow the arrow back to hire. One uninterrupted return leaves £8. The last available ticket is reserved for getting back to Zermatt.

| Action | Keyboard | Gamepad |
| --- | --- | --- |
| Move | WASD | Left stick |
| Select station | Left / Right | D-pad left / right |
| Wait | Q | D-pad up |
| Board / step off | E | Left face button |
| Skip ride | K | Top face button |
| Change view | C | Right shoulder |
| Recover on foot | Home | D-pad down |
| Switch areas at the gate | T | Right face button |

The standalone **Blackwater V2 - Elastic Band Man Fitted Railway (Test)** starts directly at Zermatt. Use that separate reference for the train alone. A physical controller and the combined manual journey need a playtest.

**Camera check on the original shortcut**  A player reported that dragging in the village did not move the camera. The scripted transfer run did not test physical mouse movement. Keep the separate camera trial under review until drag and release have been verified.

## What this build contains

The six stations are Zermatt GGB, Findelbach, Riffelalp, Riffelberg, Rotenboden and Gornergrat. Between the two termini the graded track measures 9.393 km, with about 1,484 m of ascent. Each direction takes 33 minutes from the start of closing to fully open doors. Allow an additional wait at either end.

The [verified connected source](https://github.com/liamjfx-source/elastic-band-man-2/tree/5d2edb91a54ba9b09f1480e65b9371ab023a3118) loads the two separate areas inside a private test copy. [Windows acceptance](https://github.com/liamjfx-source/elastic-band-man-2/pull/71) covers both gate choices, the 79.416 m walk, two fares, ten calls with ride skips and return to hire. The [unaccelerated service check](SERVICE.md#portable-real-time-service-result-on-24-december-2026) ran on the portable C++ model. Continuous Win64 timing is a separate test.

The trial has a temporary balance and does not use the main save, shop economy, full ski services or multiplayer. The High Ridge level remains unchanged. A permanent station and continuous physical approach remain open design decisions. Closing the game ends the session. Later camera, platform and map changes on the development branch have separate verification records. Check the source revision before expecting them in a shortcut.

## Later development builds

For a shorter journey on the [new manual trial](../../Tools/Alpine/NativeTrial/START-HERE.md#travel-at-five-times-speed), add `-Fast5` to Ride or Connection. The train moves through the landscape five times faster. Boarding and door movements stay at their ordinary pace. **Zermatt to Gornergrat takes about 7 minutes 37 seconds** from the beginning of door closure, plus any initial wait. The full panel and map show **5x**. The older desktop shortcut and the separate mouse test have different versions of the timing code.

Board at **A** or **B** for that coach. **N** or D-pad up jumps to the next station, keeping the rest of your ticket. On a detailed build with prepared glass, try [Skip to Matterhorn](SERVICE.md#see-the-matterhorn-from-a-paid-seat) on a ticket across Riffelberg. **View Matterhorn** follows the summit without skipping time when you are already in range. **Back to my view** returns to your previous camera. The earlier connected desktop build does not include these changes.

For developers, use [the connection recipe](CONNECTION.md) and the [native evidence index](NATIVE.md). Keep all private files, footage and raw logs local. The public source-only project omits the private map and character. See [data credits](SOURCES.md).
