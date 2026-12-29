# Calderwick art direction

Original AI-generated visual studies for Elastic Band Man V2. The city and vault plans drive the level geometry. These views guide architecture, lighting and materials. They do not document an Unreal build.

## Queen’s Approach

Keep the everyday city in the foreground. Buses, the station clock, warm windows and occupied upper floors should be visible before the player spots the surveillance insignia. Preserve a clear sightline to the paired towers and Crown Fell. Crowds and train service are goals for the transport and civilian teams.

![Victorian high street with a volcano beyond the ministries](01_Queens_Approach.png)

## Director Zero

Keep a clear central fight space. The machine follows a moving hero with its lens while the projected strike stays fixed. Players must be able to see the safe edge against wet decking at night. [Editable Watch assembly](../Models/Watch.obj)

![Rooftop crossing beams before impact](02_Director_Zero.png)

## Core laboratory

Visitors come out above a channel of incandescent rock. The small things on the desk help the player judge the scale of the cylinder beyond. Its three bands echo the classic character. [Editable chamber](../Models/CoreLaboratory.obj)

![An abandoned observation room, a containment vessel and a bridge over lava](03_Core_Laboratory.png)

The Wavefront exports are original, lower-detail models for the project. They use Y up and metres with adjacent MTL files. Runtime light, glass, UV patterns, collision and targeting are applied separately. Rebuild from the repository root with `python Tools/Calderwick/objects.py` using the same environment as the [local layout](../../../Design/Calderwick/FIT.md).
