# Portable dress rehearsal

This private review path reads the same camera, stages, timed dialogue, controller inputs, world events and HUD commands as the portable tests. It runs at 30 Hz and can write every frame or a subset. A deliberate footer identifies the requested pose and input. There is **no character mesh** in this instrument. An absent character in a shot does not indicate an empty slot is allowed in the game. Only the independently staged UE build can show and validate the original Coil, finger contact, animation, material response, capture, controls, framerate or device behaviour.

The offscreen diagnostic renderer uses EGL, a texture array, one shadow map, approximate light response and its own font metrics. Its stereo mix follows the recorded animation clock, spatial events and ambience gains. The editor has its own material, light, shadow, mixing and Sequencer paths. These frames are for spotting composition, cue or logic issues. They are not concept art or an Unreal gameplay capture.

## Private prerequisites

Use Linux x86-64 with a C++20 compiler, GNU make, Python 3.11+, FFmpeg with libx264 and AAC, a working EGL desktop context and OpenSans-Regular.ttf and OpenSans-Bold.ttf (pass the folder with `--font`). This run used numpy 2.3.5, scipy 1.17.0, Pillow 13.0.0, moderngl 5.13.0 and glcontext 3.3.0. Allow 2 GiB scratch and at least 3 GiB available memory for a 15 Hz recording. These are engineering allowances for desktop tools, separate from game budgets.

Keep the approved four Library inputs in `$LIB` and extracted private Media01 in `$MEDIA`. Verify their pins. Keep all outputs outside tracked paths. The transcript, envelopes, recordings and rendered frames include private material and must never be committed. No need for a donor game, saved profile or UE for this review.

```bash
make -s -j3 check PortableBuild/suites/Record
python Tools/rehearse.py "$LIB" "$MEDIA" PortableBuild/Dialogue
RUN=PortableBuild/Take
PortableBuild/suites/Record PortableBuild/Dialogue "$RUN" 2 2 training
python Tools/review_audio.py "$RUN" "$LIB" "$MEDIA" "$RUN/witness.wav"
python Tools/review_screen.py "$RUN" "$MEDIA" "$RUN/review.mp4" --width 960 --crf 20
ffprobe -v error -show_entries stream=codec_name,duration,width,height,nb_frames -of csv "$RUN/review.mp4"
ffmpeg -v error -xerror -i "$RUN/review.mp4" -f null -
```

Use fresh output names. Arguments after the run folder select geometry tier 1 or 2, frame stride 1, 2 or 3 and route `roof`, `canal` or `training` (all practice bays followed by the roofs). For a quick diagnostic, supply a fresh directory as the render target and add `--times 0.8 5 14 18 31 40 44.5 45.5` instead of writing a movie. Or use `--start 38 --end 47` for a short clip. Chapters.tsv gives actual transition times. The capture begins with the news and ends after a logical settlement reload. Tests/Recovery.cpp separately opens the save from a fresh process. Keep tracks from one take together and regenerate the take whenever source changes affect it. The binary trace has an internal writer/reader contract and is only for trusted local output from the same revision.
