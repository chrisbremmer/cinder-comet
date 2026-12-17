# Cinder Comet art room

The train and the dragon share a face. Its horns form a V on the locomotive, a smaller version watches over the reels, and the same creature tips a conductor's cap at the junction. The jackpot portrait opens that stern face into a fanged grin. Repeated forms connect the bonus rounds even when the palette and framing change.

![Indexed artwork masters before the game adds labels, numbers or effects](contact.png)

## Master plates

From the repository root, run `python3 art/cinder.py` with Pillow installed. The script draws directly into indexed pixel grids, writes the masters next to the script, and verifies the palette of every 8 × 8 tile. The build takes these PNGs through `art/pack.py`, which encodes the two bitplanes, tile attributes, fractional reel poses, lettering and effects. The source proof above can be regenerated with `PYTHONPATH=art python3 -c 'from cinder import contact; contact().save("docs/contact.png")'`.

| Plate | Pixel dimensions | Distinct tile patterns before palette and flips | Design constraint |
| --- | --- | ---: | --- |
| cabinet | 160 × 144 | 59 | Five drums, three rows, side lights on a separate palette |
| symbols | 192 × 24 | 72 | Eight symbols with three empty rows at both ends |
| blink | 40 × 24 | 13 | Three eyelid poses in five tiles each |
| cargo | 96 × 24 | 27 | Empty, brass, rose and mystery. A clear central tile holds the number |
| dragon | 24 × 72 | 27 | One serpentine wild covers a whole drum |
| title | 160 × 144 | 274 | Cast letters, passenger windows and boiler face |
| junction | 160 × 144 | 177 | A lunar trestle and a jade freight yard occupy the upper 80 pixels |
| jackpot | 160 × 144 | 249 | A new close-up of the smiling dragon leaves space for the award |

Distinct patterns count unique low two-bit pixel arrays per plate. Allocated tile counts can be higher when duplicate IDs simplify addressing or when the packer adds shifted copies.

## Working at native size

The [tile attributes](https://github.com/gbdev/pandocs/blob/master/src/Tile_Maps.md) select one of eight background ramps. Each ramp has [four RGB555 entries](https://github.com/gbdev/pandocs/blob/master/src/Palettes.md). The index divided by four selects the ramp and the remainder selects the shade. All eight ramps share a near-black first color, so a clipped edge can jump from teal to orange without a background seam. Every channel is quantized while drawing the master. These indexed PNGs target the custom GBDK packer.

The symbols increase in brightness with their rank. Coal has chipped facets, fire rises to a point and the lantern has a square cap. The two special silhouettes are a horned profile and a ticket with punched sides. Violet and mint distinguish the evening services. The oversized dragon and cargo sockets use background tiles, keeping [object slots](https://github.com/gbdev/pandocs/blob/master/src/OAM.md) available for sparks, glints and win marks even across a full line of symbols.

Review the silhouette at 1×, then enlarge by an integer with nearest-neighbor sampling. The concept studies in `art/studies.py` are layout explorations. Only the final masters pass through the cartridge packer. The definitive test is a captured ROM frame with the moving symbols, dynamic text and active palettes.

## Overdrive plates

Run `python3 art/overdrive.py` after the original generator. The 1.1 title combines the lettering with a smaller engine to keep all three modes visible. Its purple horns repeat across the five-drum transformation. Blackhorn has a symmetrical iron face and three lamps. The Star Dragon faces right, cradling a sun at the focus of the final particle burst.

| Sheet | Distinct 8×8 patterns | Role |
|---|---:|---|
| ignition | 282 | Title and three-mode selector |
| overdrive | 59 | Animated reel frame and Nova meter |
| atlas | 142 | Six branches, boss and collection |
| rival | 248 | Blackhorn duel |
| nova | 223 | Final star portrait |
| faces | 40 | Ten five-tile expressions |
| fire | 8 | Flame and spark object cycles |
| ranks | 132 | Four hand-lettered 144 × 16 banners |
| relics | 48 | Twelve 16 × 16 emblems |

`tests/art_v11.py` verifies source pixels, per-tile palettes, reserved regions and allocation. `tests/visual_audit.py` compares emulator tile data with these masters on actual reward and menu paths.

![Compiled ROM contact sheet](cinder-comet.png)
