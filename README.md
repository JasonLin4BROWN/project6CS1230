# Star Birbs at Brown – CS1230 Final Project


## Frame pipeline

1. **Shadow pass**: depth from the sun into an N×N map (256–4096). Orthographic frustum fitted to the scene's bounding sphere. Front faces culled by default.
2. **Scene pass**: sky (background + sun disc), then toon shading into an RGBA16F HDR target with two color attachments (color + view normals) and a **depth texture**.
3. **Bloom**: soft-threshold + Karis prefilter, 6-level 13-tap downsample, tent upsample **lerped** back up.
4. **Composite**: `hdr + bloom × strength` → exposure → ACES/Reinhard → gamma → screen.

## Test scene
- **Primitives**: random cubes, cones, cylinders and spheres standing on the surface (random size, yaw and palette color).
- **Triangles**: the Lab 8 triangle, double-sided, standing up like fins. They test thin geometry in the shadow map.
- **Point lights**: up to 8 colored lights hovering 0.35 above the surface. Each is drawn as a small emissive sphere so it feeds the bloom pass, and lights the planet with Project 5's attenuation `min(1, 1/(c1 + c2·d + c3·d²))`.


## Output Comparison (thanks claude)

#### Depth buffer

| Test | Settings changed from default | What it shows | Output |
| :-- | :-- | :-- | :--: |
| `depth_default` | `debugView = 1` | Depth texture (debug view 1), linearized and remapped so near = black, far = white. near 0.1 / far 30. | ![depth_default](student_outputs/project6/depth_default.png) |
| `depth_tight_range` | `debugView = 1`, `nearPlane = 4.f`, `farPlane = 8.f` | near 4 / far 8 hugs the scene: the planet now spans most of the gray ramp (much more contrast). | ![depth_tight_range](student_outputs/project6/depth_tight_range.png) |
| `depth_far_clip` | `debugView = 1`, `nearPlane = 0.1f`, `farPlane = 6.f` | Edge case: far = 6 clips the back half of the planet; the clipped area reads as background (white). | ![depth_far_clip](student_outputs/project6/depth_far_clip.png) |
| `depth_near_clip` | `debugView = 1`, `nearPlane = 4.6f`, `farPlane = 10.f` | Edge case: near = 4.6 slices off the front of the planet. Back faces are culled, so you see through the hole to the props on the far side. | ![depth_near_clip](student_outputs/project6/depth_near_clip.png) |
| `depth_close_camera` | `debugView = 1`, `nearPlane = 1.f`, `farPlane = 5.f`<br/>camera: yaw 25, pitch 20, distance 3.2 | Camera at distance 3.2 with near 1 / far 5: the sphere's curvature shows as a smooth radial gradient, props poke out darker. | ![depth_close_camera](student_outputs/project6/depth_close_camera.png) |
| `depth_normals` | `debugView = 2` | Second MRT attachment written in the same pass as depth: view-space normals (debug view 2). | ![depth_normals](student_outputs/project6/depth_normals.png) |

#### Bloom 

| Test | Settings changed from default | What it shows | Output |
| :-- | :-- | :-- | :--: |
| `bloom_off` | `bloomEnabled = false` | Reference: bloom disabled. Lamps are flat colored discs. | ![bloom_off](student_outputs/project6/bloom_off.png) |
| `bloom_default` | defaults | Defaults: threshold 1.5, knee 0.3, strength 0.8, scatter 0.7. Lamps and the rim glow; lit surfaces do not. | ![bloom_default](student_outputs/project6/bloom_default.png) |
| `bloom_only` | `debugView = 3` | Debug view 3: just the bloom texture (what gets added to the scene). | ![bloom_only](student_outputs/project6/bloom_only.png) |
| `bloom_threshold_0` | `bloomThreshold = 0.f`, `bloomKnee = 0.f` | Edge case: threshold 0, knee 0 -> every pixel contributes, the whole image gets a soft haze. | ![bloom_threshold_0](student_outputs/project6/bloom_threshold_0.png) |
| `bloom_threshold_1` | `bloomThreshold = 1.f`, `bloomKnee = 0.5f` | threshold 1.0: brightly lit white props start to glow as well as the lamps. | ![bloom_threshold_1](student_outputs/project6/bloom_threshold_1.png) |
| `bloom_threshold_3` | `bloomThreshold = 3.f` | threshold 3: only the brightest lamp cores pass the threshold. | ![bloom_threshold_3](student_outputs/project6/bloom_threshold_3.png) |
| `bloom_strength_0` | `bloomStrength = 0.f` | Edge case: strength 0 must look identical to bloom_off. | ![bloom_strength_0](student_outputs/project6/bloom_strength_0.png) |
| `bloom_strength_1_5` | `bloomStrength = 1.5f` | strength 1.5: stronger glow, but still bounded (no runaway accumulation across mips). | ![bloom_strength_1_5](student_outputs/project6/bloom_strength_1_5.png) |
| `bloom_scatter_0_2` | `bloomScatter = 0.2f` | scatter 0.2: tight glow hugging each lamp (mostly the half-res mip). | ![bloom_scatter_0_2](student_outputs/project6/bloom_scatter_0_2.png) |
| `bloom_scatter_0_95` | `bloomScatter = 0.95f` | scatter 0.95: wide, soft halo (mostly the smallest mips). | ![bloom_scatter_0_95](student_outputs/project6/bloom_scatter_0_95.png) |
| `bloom_emissive_20` | `emissiveStrength = 20.f` | Stress case: emissive 20 (5x default). Glow is brighter but stays local; this used to flood the screen. | ![bloom_emissive_20](student_outputs/project6/bloom_emissive_20.png) |
| `bloom_no_lights` | `lightCount = 0` | Edge case: 0 point lights -> nothing is above the threshold, so the image matches bloom off. | ![bloom_no_lights](student_outputs/project6/bloom_no_lights.png) |

#### Shadow mapping

| Test | Settings changed from default | What it shows | Output |
| :-- | :-- | :-- | :--: |
| `shadow_off` | `shadowsEnabled = false` | Reference: shadows disabled. Props are lit but cast nothing on the planet. | ![shadow_off](student_outputs/project6/shadow_off.png) |
| `shadow_default` | defaults | Defaults: 2048^2 map, 3x3 PCF. Every prop casts a shadow away from the sun; planet self-shadows at the terminator. | ![shadow_default](student_outputs/project6/shadow_default.png) |
| `shadow_map_view` | `debugView = 4` | Debug view 4: the depth map rendered from the sun (orthographic, fitted to the scene's bounding sphere). | ![shadow_map_view](student_outputs/project6/shadow_map_view.png) |
| `shadow_res_256` | `shadowMapSize = 256`, `pcfRadius = 0`<br/>camera: yaw 25, pitch 20, distance 3.6 | 256^2 map, no PCF: shadow edges become visibly blocky. | ![shadow_res_256](student_outputs/project6/shadow_res_256.png) |
| `shadow_res_4096` | `shadowMapSize = 4096`, `pcfRadius = 0`<br/>camera: yaw 25, pitch 20, distance 3.6 | 4096^2 map, no PCF: sharp, clean edges (same camera as shadow_res_256). | ![shadow_res_4096](student_outputs/project6/shadow_res_4096.png) |
| `shadow_pcf_0` | `shadowMapSize = 1024`, `pcfRadius = 0`<br/>camera: yaw 25, pitch 20, distance 3.6 | PCF radius 0 (1 tap): hard aliased edges. | ![shadow_pcf_0](student_outputs/project6/shadow_pcf_0.png) |
| `shadow_pcf_3` | `shadowMapSize = 1024`, `pcfRadius = 3`<br/>camera: yaw 25, pitch 20, distance 3.6 | PCF radius 3 (7x7 taps): soft, filtered edges. | ![shadow_pcf_3](student_outputs/project6/shadow_pcf_3.png) |
| `shadow_acne` | `shadowBiasMin = 0.f`, `shadowBiasSlope = 0.f`, `shadowCullFront = false` | Edge case: bias 0 AND front faces rendered into the map -> shadow acne (self-shadowing stripes) on every lit surface. | ![shadow_acne](student_outputs/project6/shadow_acne.png) |
| `shadow_acne_fixed_by_bias` | `shadowCullFront = false` | Same as shadow_acne but with the default slope-scaled bias: the acne is gone. | ![shadow_acne_fixed_by_bias](student_outputs/project6/shadow_acne_fixed_by_bias.png) |
| `shadow_acne_fixed_by_culling` | `shadowBiasMin = 0.f`, `shadowBiasSlope = 0.f` | Same as shadow_acne (bias 0) but culling front faces in the shadow pass: also acne-free. | ![shadow_acne_fixed_by_culling](student_outputs/project6/shadow_acne_fixed_by_culling.png) |
| `shadow_bias_large` | `shadowBiasMin = 0.03f`, `shadowBiasSlope = 0.03f` | Edge case: bias 0.03 -> peter-panning: shadows shrink away from the base of each prop and short props lose theirs entirely. | ![shadow_bias_large](student_outputs/project6/shadow_bias_large.png) |
| `shadow_sun_low` | `sunElevation = 5.f` | Sun elevation 5 deg: long shadows stretched across the surface. | ![shadow_sun_low](student_outputs/project6/shadow_sun_low.png) |
| `shadow_sun_high` | `sunElevation = 85.f` | Sun elevation 85 deg (overhead): short shadows, north pole fully lit. | ![shadow_sun_high](student_outputs/project6/shadow_sun_high.png) |
| `shadow_sun_behind` | `sunAzimuth = 130.f` | Back-lit (azimuth 130): only a crescent is sun-lit, shadows point toward the camera, and the rest is lit by point lights + ambient only. | ![shadow_sun_behind](student_outputs/project6/shadow_sun_behind.png) |
| `shadow_sun_visible` | `sunAzimuth = 205.f`, `sunElevation = 19.f`<br/>camera: yaw 25, pitch 0, distance 6 | Sun moved behind the planet (azimuth 205, elevation 19) with a level camera: the sun disc sits just above the planet and blooms, and every shadow points toward the camera. | ![shadow_sun_visible](student_outputs/project6/shadow_sun_visible.png) |
| `shadow_lowpoly_planet` | `planetParam1 = 4`, `planetParam2 = 6` | Edge case: planet tessellated at (4, 6). Facets that face away from the sun are shadowed cleanly (no hatching along the terminator). | ![shadow_lowpoly_planet](student_outputs/project6/shadow_lowpoly_planet.png) |

#### Test scene (stochastic + edge cases)

| Test | Settings changed from default | What it shows | Output |
| :-- | :-- | :-- | :--: |
| `scene_seed_1` | `seed = 1` | Seed 1: random layout of primitives / triangles / lights. | ![scene_seed_1](student_outputs/project6/scene_seed_1.png) |
| `scene_seed_2` | `seed = 2` | Seed 2: different random layout, same parameters. | ![scene_seed_2](student_outputs/project6/scene_seed_2.png) |
| `scene_seed_3` | `seed = 3` | Seed 3: different random layout, same parameters. | ![scene_seed_3](student_outputs/project6/scene_seed_3.png) |
| `scene_primitives_only` | `primitiveCount = 60`, `triangleCount = 0` | 60 primitives (cube / cone / cylinder / sphere), 0 triangles. | ![scene_primitives_only](student_outputs/project6/scene_primitives_only.png) |
| `scene_triangles_only` | `primitiveCount = 0`, `triangleCount = 60` | 0 primitives, 60 double-sided triangles (Lab 8 triangle). | ![scene_triangles_only](student_outputs/project6/scene_triangles_only.png) |
| `scene_lights_8` | `lightCount = 8` | 8 point lights (the maximum). | ![scene_lights_8](student_outputs/project6/scene_lights_8.png) |
| `scene_empty` | `primitiveCount = 0`, `triangleCount = 0`, `lightCount = 0` | Edge case: bare sphere, no props and no point lights. | ![scene_empty](student_outputs/project6/scene_empty.png) |

## Design Choices

**Depth buffer.** The scene FBO stores depth in a `GL_DEPTH_COMPONENT24` *texture* (not a renderbuffer as in Lab 11), so later
passes can sample it. Debug view 1 linearizes it with the camera's near/far and remaps `[near, far] → [0, 1]`.
The same pass writes view-space normals to a second color attachment (MRT), which the Project 7 outlines will use.

**Bloom.** Uses the Call of Duty: Advanced Warfare downsample/upsample chain from LearnOpenGL's "Physically Based Bloom".
- *The over-strength bug:* the old upsample used `glBlendFunc(GL_ONE, GL_ONE)`, adding every level onto a mip that already held
  its own downsample. mip0 ended up being the sum of all 6 levels (≈ 6× the thresholded energy), and the composite then
  added that on top of the scene again. The upsample now blends with `GL_CONSTANT_ALPHA` so that
  `mip[i-1] = mix(mip[i-1], up(mip[i]), scatter)`. The per-level weights `(1-s), s(1-s), …, s^(N-1)` sum to exactly 1, so the
  bloom can never be brighter than its input, however many mips there are. `scatter` controls how far the glow spreads.
- The first downsample applies a Karis average (each 2×2 box is weighted by `1/(1+luma)`) so one very bright pixel can't
  blow up a whole mip and flicker, followed by a soft-knee threshold.

**Shadow mapping.** Directional sun, orthographic light frustum fitted to the scene's bounding sphere (stable, no shimmering
as the camera moves). Lookups use a slope-scaled bias plus (2r+1)² PCF.
- Front faces are culled in the shadow pass by default. The map then stores the *back* faces, which removes acne on lit
  surfaces even with zero bias (compare `shadow_acne`, `shadow_acne_fixed_by_bias` and `shadow_acne_fixed_by_culling`).
- A fragment whose geometric (faceted) normal, from `dFdx/dFdy`, points away from the sun is in shadow by definition and
  skips the lookup. Without this, low-poly spheres showed hatching along the terminator (`shadow_lowpoly_planet`).
- The map can be resized at runtime (256–4096), and debug view 4 letterboxes it instead of stretching it.
- The sun can be moved with the azimuth/elevation sliders, by right-dragging in the viewport, or with the arrow keys.
  The light frustum is refitted every frame, and the sun is drawn as an HDR disc in the sky (a fullscreen pass that
  unprojects each pixel's view ray), so you can see where the light comes from and the disc blooms.

**Code structure (following the labs / Project 5).** Vendored `glm/` + `glew/` and a lab-style `CMakeLists.txt` replace the
old FetchContent download. Uniform locations are cached once (`cacheUniformLocations`, as in Project 5) instead of being looked up
every frame. Primitive tessellation is the Project 5 `MeshBuilder` / Lab 8 shapes. Normals of non-uniformly scaled props use the
inverse-transpose (Lab 10). Input handling picks up the Project 5 fixes: auto-repeat key releases are ignored, keys reset on
focus loss, and Cmd/Ctrl both work on macOS.

## Collaboration/References

- LearnOpenGL:
- CS1230 Labs 8–11 and Project 5 (shapes, VAO/VBO, Phong, FBOs, ShaderLoader).
- Claude (Anthropic) assisted with restructuring the code to match the labs, fixing the bloom box, and with the test cases. 

## Known Bugs
