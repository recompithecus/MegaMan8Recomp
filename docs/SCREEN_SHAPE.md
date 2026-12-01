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
reveal (`00 90 91 92 …`). On the opening beach, nearer terrain does not extend
left; the empty space there stays black. Fades, flashes, and loading still need
full-window verification.

## HUD and screen-class audit

Only the observed gameplay health/lives packet arena is mapped to the layout
policy (`0x80152900..0x80152E00`, both parities). **Screen edges** preserves
its inset from the picture left/top, while **4:3 area** leaves the native
coordinates. The Window setting does not move the pause menu. Weapon and boss
bars need a packet-source probe before extending the classified range; they
are not verified by a health/lives shot.

| Screen | Intended class and placement | Review marker / status |
|---|---|---|
| Title | Native composition; logo and authored layout stay together | Title logo; not captured at both sizes |
| Main menu | Centred menu/content | `GAME START`; not captured at both sizes |
| Options | Centred menu/content | Option labels; not captured |
| Stage select | Centred grid and subpanels | Robot Master portraits; not captured |
| Stage / boss intro | Native frame for scripted artwork and timing | Stage name / boss portrait; not captured |
| Pause / weapon menu | Centred menu/content | `WEAPON` and `ITEM` on the circuit backdrop: seen at 16:9 and portrait; chrome does not span the window; no automated marker yet |
| Rush / item menus | Centred menu/content | Open item panel, not the tab label alone; not captured |
| Auto's shop / bolt shop | Centred menu/content | Bolt price list and Auto; not captured |
| Dialogue boxes | Centred readable overlay; world anchors stay with speakers | Speaker and text; not captured |
| Results / password | Centred menu/content | Results or password heading; not captured |
| FMV | Native scanout letterboxed in black; baked composition | MDEC/depth24 plus recognisable movie; runtime pins 4:3, not visually qualified here |
| Game over | Centred menu/content | `GAME OVER` heading; not captured |
| Ending | Native frame for scripted art or film | Ending scene / credits; not captured |

This inventory is not an exhaustive runtime classifier. The pause shots are
manual marker checks, not an automated test that fails on unclassed screens.

## Live resize and entity limits

The vblank epilogue adopts the new budget for the next guest draw. OpenGL
forces a redraw on drawable changes even for static scanouts, and can repeat
the last complete picture while a parity surface is absent. Sway headless
still shows bad frames at output-mode changes; with the game process stopped,
a resize to 8K displayed its old surface in a corner. That reproduces one
failure without any new game swap. It does not establish that all incorrect
frames are compositor-only. Do not count live resize as passed.

X spawn translates the sweep at `0x80101C54`; guarded keep-alive and on-screen
sites are in `game.toml`. Y spawn inputs are still unchanged (`$a2/$a3` at
`0x80101C54`; callers construct them at `0x80101B04/08`, `0x80101B98/A8`,
`0x80101BB8/C4`, `0x80101C14/1C`). The fixed keep-alive Y bounds at
`0x80104800/10` are `camY-56` and `camY+296`. The parametric bounds at
`0x80104868/78` and the on-screen Y checks at `0x80104AB0/C4` and
`0x80104B40/5C` are also unchanged. The sprite funnel at `0x800FA050` still
has its native guest Y test. One intro screenshot shows an enemy above the
native frame, but this only proves it was drawn, not expanded activation or
keep-alive. The route did not reach a verified vertical climb or locked boss.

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
