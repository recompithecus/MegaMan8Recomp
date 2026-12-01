# Window camera: evidence and open work

Opt in through **Mods → Widescreen (Experimental) → Camera → Window**. The
feature is off by default. Choices apply at launch. No existing generic mod
option CLI or environment override was found in the runtime's argument parser
and mod option resolver. The launcher save path still needs a UI test.

## Canvas and boundaries

Use the OpenGL drawable for the size decision. The GL scene surfaces stay on
an expanded PS1 pixel grid at the chosen internal render scale. The final
pass writes directly into the drawable, sharp by default for the expanded
canvas; explicit linear or filter preferences take precedence. Forcing integer
scale would leave bars at most window sizes. Rendering sprites into a full
window-size intermediate instead would cost a second high-resolution pass
without exposing more tiles. Quantizing to symmetric native pixels can leave
a few host pixels of letterbox. The included solver supports pixel aspect as
an input; this title uses square pixels. Software and Vulkan were not qualified.

The window may reveal adjacent authored art even in a camera-locked room;
camera limits are not tile map limits. The far map only repeats an unbroken
band with at least two matching non-uniform block cycles, and only in revealed
columns supported by nearer authored layers. Empty, uniform, gapped, or
non-periodic bands do not qualify. A repeated band does not alter camera
position, native columns, depth order, or the foreground. The rule applies to
all stages, not to a stage number. It infers periodicity from content; it is
not proof of an engine wrap flag. At the Tengu rooftop, layer 2 row 1 reads
`00 a9 aa ab a9 aa ab a9 00 …`; layer 0 row 2 still has art under the left
reveal (`00 90 91 92 …`). Window uses Smart's tile-map probe on the horizontal
axis. It puts the whole drawable reveal on the available side at a map edge,
then returns to centre as map becomes available. The view can move by up to
three native pixels per guest frame. If the map cannot fill the width, any
unavoidable void is split across the sides. Actor bounds and emitted tile
columns follow the split; the underlying game camera is unchanged.

Vert+ keeps its centred reveal for now. A vertical slide needs a row probe
that distinguishes scenery gaps from map edges and per-parity Y placement
for the GL sidecars, including a zero-top or zero-bottom reveal. GL mirrors
native full-band untextured overlays through the revealed rows. Black bars surround native Window scanouts. The coloured loading
card itself does not fill the window, and fades/flashes lack a verified replay.

## HUD and screen-class audit

Only the observed gameplay health/lives packet arena is mapped to the layout
policy (`0x80152900..0x80152E00`, both parities). **Screen edges** preserves
its inset from the picture left/top, while **4:3 area** leaves the native
coordinates. The Window setting does not move the pause menu. Weapon and boss
bars need a packet-source probe before extending the classified range; they
are not verified by a health/lives shot.

| Screen | Intended class and placement | Review marker / status |
|---|---|---|
| Title | Native composition; logo and authored layout stay together | Title logo; timed attempt caught FMV instead |
| Main menu | Centred menu/content | `GAME START`; timed attempt caught a blank transition |
| Options | Centred menu/content | Option labels; not captured |
| Stage select | Centred grid and subpanels | Robot Master portraits; not captured |
| Stage / boss intro | Native frame for scripted artwork and timing | Stage name / boss portrait; not captured |
| Pause / weapon menu | Centred menu/content | `WEAPON` and `ITEM` on the circuit backdrop: seen at 16:9 and portrait; chrome does not span the window; no automated marker yet |
| Rush / item menus | Centred menu/content | Open item panel, not the tab label alone; not captured |
| Auto's shop / bolt shop | Centred menu/content | Bolt price list and Auto; not captured |
| Dialogue boxes | Centred readable overlay; world anchors stay with speakers | Speaker and text; not captured |
| Results / password | Centred menu/content | Results or password heading; not captured |
| FMV | Native scanout letterboxed in black; baked composition | MDEC/depth24 plus recognisable movie; 4:3 with black margins verified at 16:9 and portrait |
| Game over | Centred menu/content | `GAME OVER` verified in portrait after failed rooftop route; 16:9 missing |
| Ending | Native frame for scripted art or film | Ending scene / credits; not captured |

This inventory is not an exhaustive runtime classifier. The pause shots are
manual marker checks, not an automated test that fails on unclassed screens.

## Live resize and entity limits

The vblank epilogue adopts the drawable and budget for the next guest draw.
When gameplay has changed drawable mid-frame, do not swap the old canvas into
it. If the new parity surface is absent, leave the last committed buffer
alone; do not scale a hold texture to the new shape. On the beach, the game’s
GL swap log (with SDL resize events) passed all 12 transitions with no stale
layout commits and a 0–1 frame delay from the SDL event. Sway can still show
an old buffer positioned in the new output before it receives the next one.
The log is GL gameplay evidence, not a proof for every menu/backend.

Loading, title and the scripted stage/boss intro keep their authored
composition while displayed natively. Loading animation and logo currently
stay in one centred card; a separate full-window background needs a packet
provenance probe. FMV keeps its 4:3 composition because the artwork is baked
into the scanout. Ending remains unverified. The pause capture shows one
circuit surround with inset panels, not independently anchored page-wide
header/footer bands. It also shows diagonal seams; do not count it as a
chrome pass. The table above remains the gate; no runtime screen classifier
was proved.

The actor path now translates Y spawn strips and grows the room-entry scan
at `0x80101C54` using the configured vertical margin. The guarded Y keep-alive
and on-screen sites in `game.toml` apply the same policy in generated and
interpreted code. The `0x800FA050` Y loop steps through 16px tile rows and is
not an actor bound; changing it alongside the separate tile continuation
would duplicate work. The intro route did not demonstrate newly active
actors in both expanded rows. The rooftop route fell to GAME OVER and a
loading card rather than reaching a locked boss room.

Both first real caps are **unproven**. Raising the test guards from +704/+256
to +736/+288 allocated 1792×512 and 320×816 GL sidecars at 1× on aka;
`GL_MAX_TEXTURE_SIZE=16384`. Eight Tengu samples per axis counted 2,239 and 406
relocated tile packets respectively at peak. Encoded X tile bounds in the
raised-X sample reached −1024, with a right endpoint at 1036 after adding the
16-pixel sprite extent. That reaches the signed GP0 coordinate limit; the
sample does not locate the first overflowing input. The raised-Y scene had
little authored vertical coverage. The raw tile Y bounds, including sprite
extent, were 0..255 on both probes. The sampled peaks in the scanned pools
were 2/24 and 1/24 live enemy/effect slots. These are not global high-water
marks. Keep the shipping guards until a dense replay with authored art around
the boundary brackets the actual first failure on each axis.
