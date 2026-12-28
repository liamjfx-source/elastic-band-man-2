# High Ridge to Zermatt GGB

This disposable test copy contains a private map, dependencies, source, player and a measured route. Keep everything local. Do not publish the copy, logs or captures. Close the game window to stop playing. No save or production shortcut is needed.

Run Verify, Materials, then Verify again in a fresh extraction using the team's build instructions. Use `.\Run-R48.ps1 -Mode Connection` to play. You start at the existing ski-hire entrance. Use WASD or the left stick to walk, right mouse or the right stick to look, and the mouse wheel to zoom. The arrow follows the checked route in either direction. R or D-pad up reverses it. This path is steep. Transfer directly from ski hire to avoid it.

Press T or gamepad B at either entrance to load Zermatt GGB. The level change is free. Choose a station with left/right, wait with Q, board with E, change views with C and skip with K. Return to Zermatt before transferring back. The transfer button at Zermatt also works with T or B. It returns you to the entrance you used. A trial purse starts at £12, tickets cost £2 and the last £2 is reserved for Zermatt. Closing the trial ends the session.

The loaded ski area uses a dedicated transfer mode for this test. No shops, gameplay saves, lift services, persistent station construction or continuous terrain join are enabled by this prototype.

## Your last return ticket

The trial keeps the last £2 for Zermatt. Get off early on that last trip and you can continue from the same platform without paying again. Select Zermatt GGB, use Q for a downhill train and press E when the doors open. The panel shows **Paid return**. Cancelling a resumed boarding keeps the ticket and refunds no cash. Arriving at Zermatt uses up the ticket.

After returning to High Ridge you can go back to the train again. The trial keeps the same service, small-panel preference and remaining money until you close it. Time spent in the village counts. Wait with Q if the train has gone. Two fares cost £4 in total.

For a repeated connection test, run `.\Run-R48.ps1 -Mode ConnectionLoop -Pose Train -Finish Snow` in a new fitted copy. It uses only the direct gate, three visits, six rides with skips and two waits of at least 30 seconds in High Ridge. Verify the original and candidate map after the test. Keep all output local.

## Optional unified map

If Verify lists the #33 atlas adapter, use M or the left menu button at High Ridge. Press R or Y in the map or click R48 to focus on the transfer gates. Drag to pan, scroll to zoom. At low zoom the two gates share a marker. Empty ground does nothing. T cannot change level with the map open. B opens the map away from the gate and closes it anywhere. Close the map before asking to transfer.

In this variant, `.\Run-R48.ps1 -Mode ConnectionMap -Pose Train -Finish Snow` runs the direct transfer with three additional local atlas images at hire. Check the whole world, both entrance labels and the selected outside pin before accepting the receipt. This inspection runs only when explicitly selected.

In a fresh candidate, try a click and release on the gold transfer bar at each entrance. The optional atlas build also has a Map button. Opening or closing the map, dragging sideways, leaving an entrance or losing focus while pressing must never trigger travel. A new click or T or B is required. Use ConnectionExit with Direct and Walk for the scripted panel and return checks. Those input samples do not test a physical touchscreen or controller.
